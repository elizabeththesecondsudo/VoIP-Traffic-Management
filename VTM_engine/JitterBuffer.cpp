#include "RtpUtilities.h"
#include <algorithm>
#include "Logger.h"
#include <string_view>
#include "JitterBuffer.h"
#include "Utils.h"
#include <limits>

namespace VTM
{
    namespace PacketHandler
    {
        using JitterBufferIterator = std::deque<JitterBuffer::Packet>::iterator;

        std::string_view JitterBuffer::Status::Message() const noexcept
        {
            switch (code_)
            {
            case StatusCode::Ok: return "OK – packet accepted";
            case StatusCode::Duplicate: return "Duplicate packet – ignored";
            case StatusCode::Late: return "Late packet – considered too old";
            case StatusCode::Overflow: return "Buffer overflow – oldest packet removed";
            case StatusCode::Rejected: return "Packet rejected – timestamp too early";
            case StatusCode::Concealed: return "Concealed packet loss – synthetic frame generated";
            case StatusCode::Reset: return "Buffer reset – state cleared";
            case StatusCode::Empty: return "Buffer empty – no packets available";
            case StatusCode::DelayIncreased: return "Delay increased – playout shifted forward";
            case StatusCode::DelayDecreased: return "Delay decreased – playout interpolated backward";
            default: return "Unknown status code";
            }
        }

        JitterBuffer::JitterBuffer(int delay_step) noexcept 
            : delay_estimator_(delay_step)
        {
            constexpr int kDefaultMaxLateRate = 4;
            constexpr int kDefaultMargin = 0;

            SetBufferSteps(delay_step);
            SetMaxLateRate(kDefaultMaxLateRate);
            SetArrivalTolerance(kDefaultMargin);
            Reset();
        }

        void JitterBuffer::Push(std::shared_ptr<std::vector<uint8_t>> data, std::unique_ptr<PacketParser::RtpPacket> rtp_obj, Status& status)
        {
            constexpr int kLostPacketsThreshold = 20;
            constexpr size_t kMaxBufferSize = 200;

            Packet packet(data, std::move(rtp_obj));
            /* Check if packet is late */
            const bool late = (!is_reset_ && RtpUtilities::IsTimestampOlder(packet.timestamp, next_retrieval_deadline_));

            if (!is_reset_)
            {
                CleanOldPackets();
            }

            if (!is_reset_ && late) //Late packets - immediate penalty on arrival
            {
                /*As soon as we discover the packet is late we want the histogram to see that right away,
                so the cost‐function can boost the buffer size before the next playout tick.*/
                LOG_DEBUG(std::format("JitterBuffer::push(): Packet is late. ts={}", packet.timestamp));
                delay_estimator_.RecordPacketTiming(static_cast<int>(packet.timestamp) -
                    static_cast<int>(next_retrieval_deadline_) - arrival_tolerance_ts_);
            }

            if (consecutive_lost_packets_count_ > kLostPacketsThreshold)
            {
                status = StatusCode::Reset;
                Reset();
            }

            /* Only insert the packet if it's not too late */
            if (is_reset_ || RtpUtilities::IsTimestampNewerOrEqual(packet.timestamp +
                packet.duration + delay_estimator_.DelayStepTs(), next_playout_timestamp_))
            {
                if (IsDuplicatePacket(packet))
                {
                    status = StatusCode::Duplicate;
                    return;
                }

                if (buffer_.size() >= kMaxBufferSize) 
                {
                    auto remove_packet = FindOldestTimestamp();
                    if (remove_packet != buffer_.end()) 
                    {
                        status = StatusCode::Overflow;
                        buffer_.erase(remove_packet);
                    }
                }
                
                packet.arrival = (is_reset_ || late) ? 0 : next_retrieval_deadline_; //if late mark that we already charged this one
                status = StatusCode::Ok;
                buffer_.push_back(std::move(packet));
            }
            else
            {
                status = StatusCode::Rejected;
            }
        }

        std::optional<JitterBuffer::Packet> JitterBuffer::Pop(uint32_t desired_duration, Status& status)
        {
            if (buffer_.empty())
            {
                status = StatusCode::Empty;
                return std::nullopt;
            }

            if (is_reset_)
            {
                SyncPlayoutTimestampToOldest();
                is_reset_ = false;
            }

            last_returned_timestamp_ = next_playout_timestamp_;

            if (interpolation_duration_ > 0) 
            {
                status = StatusCode::Concealed;
                Packet packet;
                HandleInterpolationRequest(packet, desired_duration);
                return packet;
            }

            auto remove_packet = FindBestPacket(desired_duration);

            if (remove_packet != buffer_.end()) 
            {
                status = StatusCode::Ok;
                Packet packet;
                ConsumePacket(packet, remove_packet, desired_duration);
                return packet;
            }

            status = StatusCode::Concealed;
            Packet packet;
            ConcealPacketLoss(packet, desired_duration);
            return packet;
        }

        void JitterBuffer::AdvanceTime(Status& status)
        {
            RecalculateDelay(status);

            if (app_buffered_duration_ >= 0)
            {
                next_retrieval_deadline_ = next_playout_timestamp_ - app_buffered_duration_;
                LOG_TRACE(std::format(
                    "JitterBuffer::advance_time(): next_retrieval_deadline = {} - {} = {}",
                    next_playout_timestamp_, app_buffered_duration_, next_retrieval_deadline_));

            }
            else
            {
                next_retrieval_deadline_ = next_playout_timestamp_;
                LOG_WARNING("JitterBuffer::advance_time(): application_buffered_time < 0. Using playout timestamp directly.");
            }

            app_buffered_duration_ = 0;
        }

        void JitterBuffer::SetMaxLateRate(int max_late_rate) noexcept
        {
            if (max_late_rate <= 0) return;
            delay_estimator_.SetWindowsDuration(max_late_rate);
        }

        void JitterBuffer::SetBufferSteps(int step) noexcept
        {
            delay_estimator_.SetStepDelay(step);
            conceal_unit_duration_ = step;
        }

        void JitterBuffer::SetArrivalTolerance(int tolerance) noexcept
        {
            arrival_tolerance_ts_ = tolerance;
        }

        size_t JitterBuffer::AvailablePacketCount() const noexcept
        {
            if (is_reset_)
            {
                return buffer_.size();
            }

            return std::count_if(buffer_.begin(), buffer_.end(),
                [&](const auto& packet) 
                {
                    return RtpUtilities::IsTimestampNewerOrEqual(packet.timestamp, next_playout_timestamp_);
                });
        }

        void JitterBuffer::SetConcealer(uint32_t ssrc, std::string_view codec)
        {
            if (!concealer_)
            {
                concealer_ = std::make_unique<PlcHandler>(ssrc, codec);
            }
            else
            {
                concealer_->SetSsrc(ssrc);
            }
        }

        void JitterBuffer::RecalculateDelay(Status& status)
        {
            const int16_t optimal_delay = delay_estimator_.ComputeOptimalDelay();

            if (optimal_delay == 0)
            {
                status = StatusCode::Ok;
                return;
            }

            delay_estimator_.AdjustAllTimings(-optimal_delay);
            next_playout_timestamp_ += optimal_delay;

            if (optimal_delay < 0)
            {
                status = StatusCode::DelayDecreased;
                interpolation_duration_ = -optimal_delay;
                LOG_INFO(std::format("Delay decreased by {} ts", -optimal_delay));
            }
            else
            {
                status = StatusCode::DelayIncreased;
                LOG_INFO(std::format("Delay increased by {} ts", optimal_delay));
            }
        }

        void JitterBuffer::CleanOldPackets()
        {
            buffer_.erase(std::remove_if(buffer_.begin(), buffer_.end(),
                [&](const Packet& item)
                {
                    return RtpUtilities::IsTimestampOlderOrEqual(item.timestamp + item.duration, next_playout_timestamp_);
                }),
                buffer_.end());
        }

        bool JitterBuffer::IsDuplicatePacket(const Packet& packet) const noexcept
        {
            return std::any_of(buffer_.begin(), buffer_.end(),
                [&](const Packet& item)
                {
                    return item.timestamp == packet.timestamp && item.sequence_number == packet.sequence_number;
                });
        }

        JitterBufferIterator JitterBuffer::FindOldestTimestamp()
        {
            return std::min_element(buffer_.begin(), buffer_.end(),
                [](const Packet& a, const Packet& b)
                {
                    return a.timestamp < b.timestamp;
                });
        }

        void JitterBuffer::SyncPlayoutTimestampToOldest()
        {
            auto oldest_packet = FindOldestTimestamp();

            if (oldest_packet != buffer_.end())
            {
                next_playout_timestamp_ = oldest_packet->timestamp;
                next_retrieval_deadline_ = oldest_packet->timestamp;
            }
        }

        void JitterBuffer::HandleInterpolationRequest(Packet& packet, uint32_t desired_duration)
        {
            packet.timestamp = next_playout_timestamp_;
            packet.duration = interpolation_duration_;
            packet.sequence_number = last_returned_sequence_number_++;
            if (!concealer_) 
            {
                LOG_ERROR("No concealer set in jitter buffer!");
                return;
            }
            packet.data = concealer_->GetPacket(packet.sequence_number, packet.timestamp, packet.duration);
            auto result = PacketParser::RtpParser::Parse(*packet.data);
            if (!result)
            {
                LOG_ERROR(result.error().What());
                return;
            }
            packet.rtp_obj = std::make_unique<PacketParser::RtpPacket>(std::move(*result));
            /* Increment the pointer because it got decremented in the delay update */
            next_playout_timestamp_ += interpolation_duration_;
            interpolation_duration_ = 0;
            app_buffered_duration_ = packet.duration - desired_duration;
        }

        JitterBufferIterator JitterBuffer::FindBestPacket(uint32_t desired_duration)
        {
            if (auto jb_itr = FindExactMatch(desired_duration); jb_itr != buffer_.end()) return jb_itr;
            if (auto jb_itr = FindOverlapMatch(desired_duration); jb_itr != buffer_.end()) return jb_itr;
            if (auto jb_itr = FindFuzzyMatch(desired_duration); jb_itr != buffer_.end()) return jb_itr;
            return FindBestPartialFit(desired_duration);
        }

        /* Search the buffer for a packet with the right timestamp and spanning the whole current chunk */
        JitterBufferIterator JitterBuffer::FindExactMatch(uint32_t desired_duration)
        {
            return std::find_if(buffer_.begin(), buffer_.end(), [&](const Packet& candidate)
                {
                    return candidate.timestamp == next_playout_timestamp_ &&
                        RtpUtilities::IsTimestampNewerOrEqual(candidate.timestamp + candidate.duration,
                            next_playout_timestamp_ + desired_duration);
                });
        }

        /* If no match, try for an "older" packet that still spans (fully) the current chunk */
        JitterBufferIterator JitterBuffer::FindOverlapMatch(uint32_t desired_duration)
        {
            return std::find_if(buffer_.begin(), buffer_.end(), [&](const Packet& candidate)
                {
                    return RtpUtilities::IsTimestampOlderOrEqual(candidate.timestamp, next_playout_timestamp_) &&
                        RtpUtilities::IsTimestampNewerOrEqual(candidate.timestamp + candidate.duration,
                            next_playout_timestamp_ + desired_duration);
                });
        }

        /* If still no match, try for an "older" packet that spans part of the current chunk */
        JitterBufferIterator JitterBuffer::FindFuzzyMatch(uint32_t desired_duration)
        {
            return std::find_if(buffer_.begin(), buffer_.end(), [&](const Packet& candidate)
                {
                    return RtpUtilities::IsTimestampOlderOrEqual(candidate.timestamp, next_playout_timestamp_) &&
                        RtpUtilities::IsTimestampNewer(candidate.timestamp + candidate.duration, next_playout_timestamp_);
                });
        }

        /* If still no match, try for earliest packet possible */
        JitterBufferIterator JitterBuffer::FindBestPartialFit(uint32_t desired_duration)
        {
            bool found = false;
            uint32_t best_timestamp = 0;
            uint32_t best_duration = 0;
            auto best_match = buffer_.begin();

            for (auto candidate = buffer_.begin(); candidate != buffer_.end(); ++candidate)
            {
                /* check if packet starts within current chunk */
                if (RtpUtilities::IsTimestampOlder(candidate->timestamp, next_playout_timestamp_ + desired_duration) &&
                    RtpUtilities::IsTimestampOlderOrEqual(candidate->timestamp, next_playout_timestamp_))
                {

                    if (!found || RtpUtilities::IsTimestampOlder(candidate->timestamp, best_timestamp) ||
                        (candidate->timestamp == best_timestamp && RtpUtilities::IsTimestampOlderOrEqual(candidate->duration, best_duration)))
                    {
                        best_timestamp = candidate->timestamp;
                        best_duration = candidate->duration;
                        best_match = candidate;
                        found = true;
                    }
                }
            }

            return found ? best_match : buffer_.end();
        }

        void JitterBuffer::ConsumePacket(Packet& packet, JitterBufferIterator remove_packet, uint32_t desired_duration)
        {
            consecutive_lost_packets_count_ = 0;

            if (remove_packet->arrival != 0) //On-time packets - record arrival, update on playout
            {
                /* For packets that arrive in time, we don’t yet know how “early” they are until we actually go to play them.
                By storing arrival = m_nextRetrievalDeadline, we remember exactly when we could have first used it.
                Only at playout we compute the difference (timestamp – arrival) to see the true negative (early) or small positive (slightly late) jitter*/
                delay_estimator_.RecordPacketTiming(static_cast<int>(remove_packet->timestamp) -
                    static_cast<int>(remove_packet->arrival) - arrival_tolerance_ts_);
            }

            last_returned_timestamp_ = remove_packet->timestamp;
            last_returned_sequence_number_ = remove_packet->sequence_number;
            /* Point to the end of the current packet */
            next_playout_timestamp_ = remove_packet->timestamp + remove_packet->duration;
            app_buffered_duration_ = remove_packet->duration - desired_duration;

            packet = std::move(*remove_packet);
            buffer_.erase(remove_packet);
        }

        void JitterBuffer::ConcealPacketLoss(Packet& packet, uint32_t desired_duration)
        {
            consecutive_lost_packets_count_++;
            /* Should we force an increase in the buffer or just do normal interpolation? */
            const int16_t optimal_delay = delay_estimator_.ComputeOptimalDelay();
            const bool insertion = (optimal_delay < 0);
            uint32_t conceal_duration;

            if (insertion) /* Need to increase buffering */
            {
                conceal_duration = -optimal_delay;
                /* Shift histogram to compensate */
                delay_estimator_.AdjustAllTimings(conceal_duration);
                /* Don't move the m_nextPlayoutTimestamp forward */
            }
            else /* Normal packet loss */
            {
                conceal_duration = Utils::RoundDown(desired_duration, conceal_unit_duration_);
                next_playout_timestamp_ += conceal_duration;
            }

            packet.timestamp = next_playout_timestamp_;
            packet.duration = conceal_duration;
            packet.sequence_number = last_returned_sequence_number_++;
            if (!concealer_)
            {
                LOG_ERROR("No concealer set in jitter buffer!");
                return;
            }
            packet.data = concealer_->GetPacket(packet.sequence_number, packet.timestamp, packet.duration);
            auto result = PacketParser::RtpParser::Parse(*packet.data);
            if (!result)
            {
                LOG_ERROR(result.error().What());
                return;
            }
            packet.rtp_obj = std::make_unique<PacketParser::RtpPacket>(std::move(*result));
            app_buffered_duration_ = static_cast<int>(packet.duration) - static_cast<int>(desired_duration);
        }

        void JitterBuffer::Reset()
        {
            buffer_.clear();
            delay_estimator_.Reset();
            next_playout_timestamp_ = 0;
            next_retrieval_deadline_ = 0;
            last_returned_timestamp_ = 0;
            is_reset_ = true;
            consecutive_lost_packets_count_ = 0;
            app_buffered_duration_ = 0;
            last_returned_sequence_number_ = 0;
            arrival_tolerance_ts_ = 0;
        }
    }
}