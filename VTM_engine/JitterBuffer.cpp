#include "RtpUtilities.h"
#include <algorithm>
#include "Logger.h"
#include <string>
#include "JitterBuffer.h"
#include "Utils.h"
#include <limits>

namespace VTM
{
    namespace PacketHandler
    {
        using JitterBufferIterator = std::deque<JitterBuffer::JitterBufferPacket>::iterator;

        JitterBuffer::JitterBuffer(int delay_step) noexcept
        {
            constexpr int kDefaultMaxLateRate = 4;
            constexpr int kDefaultMargin = 0;

            set_buffer_steps(delay_step);
            set_max_late_rate(kDefaultMaxLateRate);
            set_arrival_tolerance(kDefaultMargin);
            reset();
        }

        void JitterBuffer::push(std::shared_ptr<std::vector<uint8_t>> data, std::unique_ptr<PacketParser::RtpPacket> rtp_obj)
        {
            constexpr int kLostPacketsThreshold = 20;

            JitterBufferPacket packet(data, std::move(rtp_obj));
            /* Check if packet is late */
            const bool late = (!is_reset_ && RtpUtilities::is_timestamp_older(packet.timestamp, next_retrieval_deadline_));

            if (!is_reset_)
            {
                clean_old_packets();
            }

            if (!is_reset_ && late) //Late packets - immediate penalty on arrival
            {
                /*As soon as we discover the packet is late we want the histogram to see that right away,
                so the cost‐function can boost the buffer size before the next playout tick.*/
                LOG_DEBUG(std::format("JitterBuffer::push(): Packet is late. ts={}", packet.timestamp));
                record_packet_timing(static_cast<int>(packet.timestamp) - static_cast<int>(next_retrieval_deadline_) - arrival_tolerance_ts_);
            }

            if (consecutive_lost_packets_count_ > kLostPacketsThreshold)
            {
                LOG_DEBUG("JitterBuffer::push(): Packet loss threshold reached. Triggering reset.");
                reset();
            }
            /* Only insert the packet if it's not too late */
            if (is_reset_ || RtpUtilities::is_timestamp_newer_or_equal(packet.timestamp + packet.duration + delay_step_size_, next_playout_timestamp_))
            {
                if (is_duplicate_packet(packet))
                {
                    LOG_DEBUG(std::format("JitterBuffer::push(): Duplicate RTP packet ignored. ts={}", packet.timestamp));
                }
                else
                {
                    packet.arrival = (is_reset_ || late) ? 0 : next_retrieval_deadline_; //if late mark that we already charged this one
                    LOG_DEBUG(std::format("JitterBuffer::push(): Packet accepted, ts={}", packet.timestamp));
                    buffer_.push_back(std::move(packet));
                }
            }
            else
            {
                LOG_DEBUG(std::format("JitterBuffer::push(): Packet rejected, ts={}", packet.timestamp));
            }
        }

        std::optional<JitterBuffer::JitterBufferPacket> JitterBuffer::pop(uint32_t desired_duration)
        {
            if (buffer_.empty())
            {
                LOG_DEBUG("JitterBuffer::pop(): Buffer empty.");
                return std::nullopt;
            }

            if (is_reset_)
            {
                sync_playout_timestamp_to_oldest();
                is_reset_ = false;
            }

            last_returned_timestamp_ = next_playout_timestamp_;

            if (interpolation_duration_ > 0) 
            {
                LOG_DEBUG("JitterBuffer::pop(): Interpolation triggered.");
                JitterBufferPacket packet;
                handle_interpolation_request(packet, desired_duration);
                return packet;
            }

            auto remove_packet = find_best_packet(desired_duration);

            if (remove_packet != buffer_.end()) 
            {
                LOG_DEBUG("JitterBuffer::pop(): Found suitable packet.");
                JitterBufferPacket packet;
                consume_packet(packet, remove_packet, desired_duration);
                return packet;
            }

            LOG_DEBUG("JitterBuffer::pop(): Packet loss – performing concealment.");
            JitterBufferPacket packet;
            conceal_packet_loss(packet, desired_duration);
            return packet;
        }

        void JitterBuffer::advance_time()
        {
            LOG_DEBUG("JitterBuffer::advance_time(): advancing time...");

            recalculate_delay();

            if (app_buffered_duration_ >= 0)
            {
                next_retrieval_deadline_ = next_playout_timestamp_ - app_buffered_duration_;
                LOG_DEBUG(std::format(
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

        void JitterBuffer::set_remaining_duration(int remaining)
        {
            recalculate_delay();
            next_retrieval_deadline_ = next_playout_timestamp_ - remaining;
        }

        void JitterBuffer::set_max_late_rate(int max_late_rate) noexcept
        {
            if (max_late_rate <= 0) return;
            late_packet_window_duration_ = 100 * kTopDelay / max_late_rate;
            late_packet_subwindow_duration_ = late_packet_window_duration_ / kTimingHistoryCount;
        }

        void JitterBuffer::set_buffer_steps(int step) noexcept
        {
            delay_step_size_ = step;
            conceal_unit_duration_ = step;
        }

        void JitterBuffer::set_arrival_tolerance(int tolerance) noexcept
        {
            arrival_tolerance_ts_ = tolerance;
        }

        size_t JitterBuffer::get_available_packet_count() const noexcept
        {
            if (is_reset_)
            {
                return buffer_.size();
            }

            return std::count_if(buffer_.begin(), buffer_.end(),
                [&](const auto& packet) 
                {
                    return RtpUtilities::is_timestamp_newer_or_equal(packet.timestamp, next_playout_timestamp_);
                });
        }

        void JitterBuffer::set_concealer(uint32_t ssrc, const std::string& codec)
        {
            if (!concealer_)
            {
                concealer_ = std::make_unique<PlcHandler>(ssrc, codec);
            }
            else
            {
                concealer_->set_ssrc(ssrc);
            }
        }

        int16_t JitterBuffer::compute_optimal_delay()
        {
            constexpr int kPenalty = 4;

            /* Number of packet timings we have received (including those we didn't keep) */
            const size_t total_count = delay_histogram_.total_timings();
            if (total_count == 0) return 0;

            /* Compute cost for one lost packet */
            const float penalty_factor = static_cast<float>(latency_cost_factor_ * late_packet_window_duration_) / total_count;

            std::array<size_t, kTimingHistoryCount> positions = { 0 };
            int best_delay = 0;
            int worst_delay = 0;
            int best_cost = std::numeric_limits<int>::max();
            int16_t optimal_delay = 0;
            int late_packet_count = 0;
            bool penalty_applied = false;

            for (size_t round = 0; round < kTopDelay; ++round)
            {
                int best_history = -1;
                int latest = std::numeric_limits<int16_t>::max();
                /* Pick latest among all sub-windows */
                for (size_t history = 0; history < kTimingHistoryCount; ++history)
                {
                    const auto& timings = delay_histogram_[history]->timings();
                    const size_t position = positions[history];

                    if (position < timings.size() && timings[position] < latest)
                    {
                        latest = timings[position];
                        best_history = static_cast<int>(history);
                    }
                }

                if (best_history < 0) break;

                if (round == 0) worst_delay = latest;

                best_delay = latest;

                latest = Utils::round_down(latest, delay_step_size_);
                ++positions[best_history];
                /* Actual cost function that tells us how bad using this delay would be
                *Cost = latency + penalty for packets arriving too late
                */
                const int cost = -latest + static_cast<int>(penalty_factor * late_packet_count);
                if (cost < best_cost)
                {
                    best_cost = cost;
                    optimal_delay = static_cast<int16_t>(latest);
                }
                /* For the next timing we will consider, there will be one more late packet to count */
                ++late_packet_count;
                /* penalty if we're going to increase the amount of late packets (hysteresis) */
                if (latest >= 0 && !penalty_applied)
                {
                    penalty_applied = true;
                    late_packet_count += kPenalty; /* Introduce cost inflation to discourage delay increase */
                }
            }

            const int delay_range = best_delay - worst_delay;
            // Increase the penalty factor proportionally to jitter variability
            latency_cost_factor_ = 1 + delay_range / kTopDelay;

            if (total_count < kTopDelay && optimal_delay > 0) return 0;

            return optimal_delay;
        }

        void JitterBuffer::record_packet_timing(int timing)
        {
            /*Negative timing - packet arrived after its playback deadline (truly late).*/
            /*Positive timing - packet arrived before it was needed (extra headroom).*/
            timing = std::clamp(timing, static_cast<int>(std::numeric_limits<int16_t>::min()), static_cast<int>(std::numeric_limits<int16_t>::max()));

            /* If the current sub-window is full, perform a rotation and discard oldest sub-widow */
            if (delay_histogram_[0]->total_timings_observed() >= late_packet_subwindow_duration_)
            {
                delay_histogram_.rotate();
            }

            delay_histogram_[0]->record_timing(timing);
        }

        void JitterBuffer::adjust_all_timings(int16_t amount)
        {
            /*Compensate all timings when we do an adjustment of the buffering */
            for (size_t i = 0; i < kTimingHistoryCount; ++i)
            {
                delay_histogram_[i]->shift_timings(amount);
            }
        }

        void JitterBuffer::recalculate_delay()
        {
            const int16_t optimal_delay = compute_optimal_delay();

            if (optimal_delay == 0)
            {
                LOG_DEBUG("JitterBuffer::update_delay(): no delay adjustment needed. opt=0");
                return;
            }

            adjust_all_timings(-optimal_delay);
            next_playout_timestamp_ += optimal_delay;

            if (optimal_delay < 0)
            {
                interpolation_duration_ = -optimal_delay;
                LOG_DEBUG(std::format(
                    "JitterBuffer::update_delay(): advanced playout backwards (interpolation). opt={}, next_playout={}, interpolation_requested={}",
                    optimal_delay, next_playout_timestamp_, interpolation_duration_));
            }
            else
            {
                LOG_DEBUG(std::format(
                    "JitterBuffer::update_delay(): delayed playout forward. opt={}, next_playout={}",
                    optimal_delay, next_playout_timestamp_));
            }
        }

        void JitterBuffer::clean_old_packets()
        {
            buffer_.erase(std::remove_if(buffer_.begin(), buffer_.end(),
                [&](const JitterBufferPacket& item)
                {
                    return RtpUtilities::is_timestamp_older_or_equal(item.timestamp + item.duration, next_playout_timestamp_);
                }),
                buffer_.end());
        }

        bool JitterBuffer::is_duplicate_packet(const JitterBufferPacket& packet) const noexcept
        {
            return std::any_of(buffer_.begin(), buffer_.end(),
                [&](const JitterBufferPacket& item)
                {
                    return item.timestamp == packet.timestamp && item.sequence_number == packet.sequence_number;
                });
        }

        void JitterBuffer::sync_playout_timestamp_to_oldest()
        {
            /* Find the oldest packet */
            auto oldest_packet = std::min_element(buffer_.begin(), buffer_.end(),
                [](const JitterBufferPacket& a, const JitterBufferPacket& b)
                {
                    return a.timestamp < b.timestamp;
                });

            if (oldest_packet != buffer_.end())
            {
                next_playout_timestamp_ = oldest_packet->timestamp;
                next_retrieval_deadline_ = oldest_packet->timestamp;
            }
        }

        void JitterBuffer::handle_interpolation_request(JitterBufferPacket& packet, uint32_t desired_duration)
        {
            packet.timestamp = next_playout_timestamp_;
            packet.duration = interpolation_duration_;
            packet.sequence_number = last_returned_sequence_number_++;
            packet.data = concealer_->get_packet(packet.sequence_number, packet.timestamp, packet.duration);
            packet.rtp_obj = std::make_unique<PacketParser::RtpPacket>(*packet.data);
            /* Increment the pointer because it got decremented in the delay update */
            next_playout_timestamp_ += interpolation_duration_;
            interpolation_duration_ = 0;
            app_buffered_duration_ = packet.duration - desired_duration;
        }

        JitterBufferIterator JitterBuffer::find_best_packet(uint32_t desired_duration) 
        {
            if (auto jb_itr = find_exact_match(desired_duration); jb_itr != buffer_.end()) return jb_itr;
            if (auto jb_itr = find_overlap_match(desired_duration); jb_itr != buffer_.end()) return jb_itr;
            if (auto jb_itr = find_fuzzy_match(desired_duration); jb_itr != buffer_.end()) return jb_itr;
            return find_best_partial_fit(desired_duration);
        }

        /* Search the buffer for a packet with the right timestamp and spanning the whole current chunk */
        JitterBufferIterator JitterBuffer::find_exact_match(uint32_t desired_duration) 
        {
            return std::find_if(buffer_.begin(), buffer_.end(), [&](const JitterBufferPacket& candidate)
                {
                    return candidate.timestamp == next_playout_timestamp_ &&
                        RtpUtilities::is_timestamp_newer_or_equal(candidate.timestamp + candidate.duration,
                            next_playout_timestamp_ + desired_duration);
                });
        }

        /* If no match, try for an "older" packet that still spans (fully) the current chunk */
        JitterBufferIterator JitterBuffer::find_overlap_match(uint32_t desired_duration) 
        {
            return std::find_if(buffer_.begin(), buffer_.end(), [&](const JitterBufferPacket& candidate)
                {
                    return RtpUtilities::is_timestamp_older_or_equal(candidate.timestamp, next_playout_timestamp_) &&
                        RtpUtilities::is_timestamp_newer_or_equal(candidate.timestamp + candidate.duration,
                            next_playout_timestamp_ + desired_duration);
                });
        }

        /* If still no match, try for an "older" packet that spans part of the current chunk */
        JitterBufferIterator JitterBuffer::find_fuzzy_match(uint32_t desired_duration) 
        {
            return std::find_if(buffer_.begin(), buffer_.end(), [&](const JitterBufferPacket& candidate)
                {
                    return RtpUtilities::is_timestamp_older_or_equal(candidate.timestamp, next_playout_timestamp_) &&
                        RtpUtilities::is_timestamp_newer(candidate.timestamp + candidate.duration, next_playout_timestamp_);
                });
        }

        /* If still no match, try for earliest packet possible */
        JitterBufferIterator JitterBuffer::find_best_partial_fit(uint32_t desired_duration) 
        {
            bool found = false;
            uint32_t best_timestamp = 0;
            uint32_t best_duration = 0;
            auto best_match = buffer_.begin();

            for (auto candidate = buffer_.begin(); candidate != buffer_.end(); ++candidate)
            {
                /* check if packet starts within current chunk */
                if (RtpUtilities::is_timestamp_older(candidate->timestamp, next_playout_timestamp_ + desired_duration) &&
                    RtpUtilities::is_timestamp_newer_or_equal(candidate->timestamp, next_playout_timestamp_))
                {

                    if (!found || RtpUtilities::is_timestamp_older(candidate->timestamp, best_timestamp) ||
                        (candidate->timestamp == best_timestamp && RtpUtilities::is_timestamp_newer(candidate->duration, best_duration)))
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

        void JitterBuffer::consume_packet(JitterBufferPacket& packet, JitterBufferIterator remove_packet, uint32_t desired_duration)
        {
            consecutive_lost_packets_count_ = 0;

            if (remove_packet->arrival != 0) //On-time packets - record arrival, update on playout
            {
                /* For packets that arrive in time, we don’t yet know how “early” they are until we actually go to play them.
                By storing arrival = m_nextRetrievalDeadline, we remember exactly when we could have first used it.
                Only at playout we compute the difference (timestamp – arrival) to see the true negative (early) or small positive (slightly late) jitter*/
                record_packet_timing(static_cast<int>(remove_packet->timestamp) -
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

        void JitterBuffer::conceal_packet_loss(JitterBufferPacket& packet, uint32_t desired_duration)
        {
            consecutive_lost_packets_count_++;
            /* Should we force an increase in the buffer or just do normal interpolation? */
            const int16_t optimal_delay = compute_optimal_delay();
            const bool insertion = (optimal_delay < 0);
            uint32_t conceal_duration;

            if (insertion) /* Need to increase buffering */
            {
                conceal_duration = -optimal_delay;
                /* Shift histogram to compensate */
                adjust_all_timings(conceal_duration);
                /* Don't move the m_nextPlayoutTimestamp forward */
            }
            else /* Normal packet loss */
            {
                conceal_duration = Utils::round_down(desired_duration, conceal_unit_duration_);
                next_playout_timestamp_ += conceal_duration;
            }

            packet.timestamp = next_playout_timestamp_;
            packet.duration = conceal_duration;
            packet.sequence_number = last_returned_sequence_number_++;
            packet.data = concealer_->get_packet(packet.sequence_number, packet.timestamp, packet.duration);
            packet.rtp_obj = std::make_unique<PacketParser::RtpPacket>(*packet.data);
            app_buffered_duration_ = static_cast<int>(packet.duration) - static_cast<int>(desired_duration);
        }

        void JitterBuffer::reset()
        {
            constexpr int kDefaultTradeoff = 1;

            buffer_.clear();
            next_playout_timestamp_ = 0;
            next_retrieval_deadline_ = 0;
            is_reset_ = true;
            consecutive_lost_packets_count_ = 0;
            app_buffered_duration_ = 0;
            latency_cost_factor_ = kDefaultTradeoff;
            last_returned_sequence_number_ = 0;
            arrival_tolerance_ts_ = 0;
            delay_histogram_.reset();
        }
    }
}