#include "JitterBuffer.h"
#include "RtpUtilities.h"
#include <algorithm>
#include "Logger.h"
#include "string"

namespace VTM
{
	namespace packetHandler
	{
        using JitterBufferIterator = std::deque<JitterBuffer::JitterBufferPacket>::iterator;

        JitterBuffer::JitterBuffer(int delay_step) 
        {
            set_buffer_steps(delay_step);
            set_max_late_rate(DEFAULT_MAX_LATE_RATE);
            set_arrival_tolerance(DEFAULT_MARGIN);
            reset();
        }

        JitterBuffer::StatusType JitterBuffer::push(std::shared_ptr<std::vector<uint8_t>> data, std::shared_ptr<PacketParser::RtpPacket> rtp_obj)
        {
            JitterBufferPacket packet(data, rtp_obj);
            /* Check if packet is late */
            const bool late = (!m_isResetPending && RtpUtilities::is_timestamp_older(packet.timestamp, m_nextRetrievalDeadline));

            if (!m_isResetPending)
            {
                clean_old_packets();
            }

            if (!m_isResetPending && late) //Late packets - immediate penalty on arrival
            {
                /*As soon as we discover the packet is late we want the histogram to see that right away,
                so the cost‐function can boost the buffer size before the next playout tick.*/
                LOG_DEBUG("JitterBuffer::push(): Packet is late. ts=" + std::to_string(packet.timestamp));
                update_timings(static_cast<int>(packet.timestamp) - static_cast<int>(m_nextRetrievalDeadline) - m_arrivalTolerance);
            }

            if (m_consecutiveLostPacketsCount > LOST_PACKETS_THRESHOLD)
            {
                LOG_DEBUG("JitterBuffer::push(): Packet loss threshold reached. Triggering reset.");
                reset();
            }
            /* Only insert the packet if it's not too late */
            if (m_isResetPending || RtpUtilities::is_timestamp_newer_or_equal(packet.timestamp + packet.duration + m_delayAdjustmentStep, m_nextPlayoutTimestamp))
            {
                if (find_duplicates(packet))
                {
                    LOG_DEBUG("JitterBuffer::push(): Duplicate RTP packet ignored. ts=" + std::to_string(packet.timestamp));
                    return JITTER_BUFFER_DUPLICATE;
                }

                packet.arrival = (m_isResetPending || late) ? 0 : m_nextRetrievalDeadline; //if late mark that we already charged this one
                LOG_DEBUG("JitterBuffer::push(): Packet accepted, ts=" + std::to_string(packet.timestamp));
                m_buffer.push_back(std::move(packet));
                return JITTER_BUFFER_OK;
            }
            else
            {
                LOG_DEBUG("JitterBuffer::push(): Packet rejected, ts=" + std::to_string(packet.timestamp));
            }
            return JITTER_BUFFER_TOO_OLD;
        }

        JitterBuffer::StatusType JitterBuffer::pop(JitterBufferPacket& packet, uint32_t desired_duration)
        {
            if (m_buffer.empty())
            {
                LOG_DEBUG("JitterBuffer::pop(): Buffer empty, returning null packet.");
                return JITTER_BUFFER_EMPTY;
            }
            /* Syncing on the first call */
            if (m_isResetPending)
            {
                align_playout_timestamp();
                m_isResetPending = false;
            }

            m_lastReturnedTimestamp = m_nextPlayoutTimestamp;

            if (m_interpolationRequested != 0)
            {
                LOG_DEBUG("JitterBuffer::pop(): Interpolation triggered. duration=" + std::to_string(m_interpolationRequested));
                handle_interpolation_request(packet, desired_duration);
                return JITTER_BUFFER_INSERTION;
            }

            auto remove_packet = find_best_packet(desired_duration);

            if (remove_packet != m_buffer.end())
            {
                LOG_DEBUG("JitterBuffer::pop(): Selected packet ts=" + std::to_string(remove_packet->timestamp));
                process_selected_packet(packet, remove_packet, desired_duration);
                return JITTER_BUFFER_OK;
            }

            LOG_DEBUG("JitterBuffer::pop(): Packet loss, no suitable packet found.");
            return handle_packet_loss(packet, desired_duration);
        }

        void JitterBuffer::advance_time()
        {
            LOG_DEBUG("JitterBuffer::advance_time(): advancing time...");

            update_delay();

            if (m_applicationBufferedTime >= 0)
            {
                m_nextRetrievalDeadline = m_nextPlayoutTimestamp - m_applicationBufferedTime;
                LOG_DEBUG("JitterBuffer::advance_time(): next_retrieval_deadline = next_playout_timestamp - application_buffered_time = " +
                    std::to_string(m_nextPlayoutTimestamp) + " - " + std::to_string(m_applicationBufferedTime) +
                    " = " + std::to_string(m_nextRetrievalDeadline));
            }
            else 
            {
                m_nextRetrievalDeadline = m_nextPlayoutTimestamp;
                LOG_WARNING("JitterBuffer::advance_time(): application_buffered_time < 0. Using playout timestamp directly.");
            }

            m_applicationBufferedTime = 0;
        }

        void JitterBuffer::set_remaining_duration(int remaining)
        {
            update_delay();
            m_nextRetrievalDeadline = m_nextPlayoutTimestamp - remaining;
        }

        void JitterBuffer::adapt_buffer(uint32_t jitter_ticks)
        {
            constexpr int SAFETY_STEPS = 1;   
            constexpr int MIN_MARGIN_STEPS = 0;
            constexpr int MAX_MARGIN_STEPS = 50;     

            int required_steps = (static_cast<int>(jitter_ticks) + m_delayAdjustmentStep - 1) / 
                m_delayAdjustmentStep + SAFETY_STEPS;  
            int prev_steps = m_arrivalTolerance / m_delayAdjustmentStep;
            int new_steps = prev_steps;

            if (required_steps > prev_steps)
            {
                new_steps = required_steps;
            }
            else if (required_steps < prev_steps)
            {
                new_steps = prev_steps - 1;
            }

            new_steps = std::clamp(new_steps, MIN_MARGIN_STEPS, MAX_MARGIN_STEPS);
            int new_tolerance = new_steps * m_delayAdjustmentStep;
            set_arrival_tolerance(new_tolerance);
        }

        void JitterBuffer::set_max_late_rate(int max_late_rate)
        {
            m_maximumLatePacketRate = max_late_rate;
            m_latePacketWindowDuration = 100 * TOP_DELAY / max_late_rate;
            m_latePacketSubwindowDuration = m_latePacketWindowDuration / TIMING_HISTORY_COUNT;
        }

        void JitterBuffer::set_buffer_steps(int step)
        {
            m_delayAdjustmentStep = step;
            m_concealmentUnitSize = step;
        }

        void JitterBuffer::set_arrival_tolerance(int tolerance)
        {
            m_arrivalTolerance = tolerance;
        }

        size_t JitterBuffer::get_available_packet_count() const
        {
            if (m_isResetPending)
            {
                return m_buffer.size();
            }
            else
            {
                size_t count = 0;
                for (const JitterBufferPacket& packet : m_buffer)
                {
                    if (RtpUtilities::is_timestamp_newer_or_equal(packet.timestamp, m_nextPlayoutTimestamp))
                        count++;
                }
                return count;
            }
        }

        void JitterBuffer::set_concealer(uint32_t ssrc, std::string_view codec)
        {
            if (!m_concealer)
            {
                m_concealer = std::make_unique<PlcHandler>(ssrc, codec);
            }
            else
            {
                m_concealer->set_ssrc(ssrc);
            }
        }

        int16_t JitterBuffer::compute_optimal_delay()
        {
            /* Number of packet timings we have received (including those we didn't keep) */
            int total_count = 0;
            for (const auto& h : m_internalTimingHistories)
                total_count += h.m_totalTimingCount;

            if (total_count == 0)
                return 0;
            /* Compute cost for one lost packet */
            float penalty_factor = static_cast<float>(m_latencyTradeoff * m_latePacketWindowDuration)
                / total_count;

            std::array<size_t, TIMING_HISTORY_COUNT> positions = { 0 };
            int best_delay = 0;
            int worst_delay = 0;

            int best_cost = INT_MAX;
            int16_t optimal_delay = 0;

            int late_packet_count = 0;
            bool penalty_applied = false;

            for (int round = 0; round < TOP_DELAY; ++round)
            {
                int best_history = -1;
                int latest = INT16_MAX;
                /* Pick latest among all sub-windows */
                for (size_t h = 0; h < TIMING_HISTORY_COUNT; ++h)
                {
                    const auto& timings = m_internalTimingHistories[h].m_timings;
                    if (positions[h] < timings.size() && timings[positions[h]] < latest)
                    {
                        latest = timings[positions[h]];
                        best_history = static_cast<int>(h);
                    }
                }

                if (best_history < 0)
                    break;

                if (round == 0)
                {
                    worst_delay = latest;
                }
  
                best_delay = latest;

                latest = round_down(latest, m_delayAdjustmentStep);
                positions[best_history]++;
                /* Actual cost function that tells us how bad using this delay would be
                *Cost = latency + penalty for packets arriving too late
                */
                int cost = -latest + static_cast<int>(penalty_factor * late_packet_count);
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
                    late_packet_count += PENALTY; /* Introduce cost inflation to discourage delay increase */
                }
            }

            int delay_range = worst_delay - best_delay;
            m_latencyTradeoff = 1 + delay_range / TOP_DELAY;

            if (total_count < TOP_DELAY && optimal_delay > 0)
                return 0;

            return optimal_delay;
        }

        void JitterBuffer::update_timings(int timing)
        {
            /*Negative timing - packet arrived after its playback deadline (truly late).*/
            if (timing < INT16_MIN)
                timing = INT16_MIN;
            /*Positive timing - packet arrived before it was needed (extra headroom).*/
            if (timing > INT16_MAX)
                timing = INT16_MAX;
            /* If the current sub-window is full, perform a rotation and discard oldest sub-widow */
            if (m_timingHistoriesPtrs[0]->m_totalTimingCount >= m_latePacketSubwindowDuration)
            {
                TimingHistory* temp = m_timingHistoriesPtrs[m_timingHistoriesPtrs.size() - 1];
                for (size_t i = m_timingHistoriesPtrs.size() - 1; i >= 1; i--)
                    m_timingHistoriesPtrs[i] = m_timingHistoriesPtrs[i - 1];
                m_timingHistoriesPtrs[0] = temp;
                m_timingHistoriesPtrs[0]->initialize();
            }
            m_timingHistoriesPtrs[0]->add_timing(timing);
        }

        void JitterBuffer::shift_timings(int16_t amount)
        {
            /*Compensate all timings when we do an adjustment of the buffering */
            for (TimingHistory* buffer_ptr : m_timingHistoriesPtrs)
                buffer_ptr->shift_timing(amount);
        }

        void JitterBuffer::update_delay()
        {
            int16_t opt = compute_optimal_delay();

            if (opt == 0)
            {
                LOG_DEBUG("JitterBuffer::update_delay(): no delay adjustment needed. opt=0");
                return;
            }

            shift_timings(-opt);
            m_nextPlayoutTimestamp += opt;

            if (opt < 0)
            {
                m_interpolationRequested = -opt;
                LOG_DEBUG("JitterBuffer::update_delay(): advanced playout backwards (interpolation). "
                    "opt=" + std::to_string(opt) +
                    ", next_playout=" + std::to_string(m_nextPlayoutTimestamp) +
                    ", interpolation_requested=" + std::to_string(m_interpolationRequested));
            }
            else 
            {
                LOG_DEBUG("JitterBuffer::update_delay(): delayed playout forward. "
                    "opt=" + std::to_string(opt) +
                    ", next_playout=" + std::to_string(m_nextPlayoutTimestamp));
            }
        }

        void JitterBuffer::clean_old_packets()
        {
            m_buffer.erase(std::remove_if(m_buffer.begin(), m_buffer.end(),
                [this](const JitterBufferPacket& item)
                {
                    return RtpUtilities::is_timestamp_older_or_equal(item.timestamp + item.duration, m_nextPlayoutTimestamp);
                }),
                m_buffer.end());
        }

        bool JitterBuffer::find_duplicates(const JitterBufferPacket& packet) const
        {
            return std::any_of(m_buffer.begin(), m_buffer.end(),
                [&](const JitterBufferPacket& item)
                {
                    return item.timestamp == packet.timestamp && item.sequence_number == packet.sequence_number;
                });
        }

        void JitterBuffer::align_playout_timestamp()
        {
            /* Find the oldest packet */
            auto oldest_packet = std::min_element(m_buffer.begin(), m_buffer.end(),
                [](const JitterBufferPacket& a, const JitterBufferPacket& b)
                {
                    return a.timestamp < b.timestamp;
                });

            if (oldest_packet != m_buffer.end())
            {
                m_nextPlayoutTimestamp = oldest_packet->timestamp;
                m_nextRetrievalDeadline = oldest_packet->timestamp;
            }
        }

        void JitterBuffer::handle_interpolation_request(JitterBufferPacket& packet, uint32_t desired_duration)
        {
            packet.timestamp = m_nextPlayoutTimestamp;
            packet.duration = m_interpolationRequested;
            packet.sequence_number = m_lastReturnedSequenceNumber++;
            packet.data = m_concealer->get_packet(packet.sequence_number, packet.timestamp, packet.duration);
            packet.rtp_obj = std::make_shared<PacketParser::RtpPacket>(*packet.data);
            /* Increment the pointer because it got decremented in the delay update */
            m_nextPlayoutTimestamp += m_interpolationRequested;
            m_interpolationRequested = 0;
            m_applicationBufferedTime = packet.duration - desired_duration;
        }

        JitterBufferIterator JitterBuffer::find_best_packet(uint32_t desired_duration)
        {
            if (auto it = find_exact_match(desired_duration); it != m_buffer.end()) return it;
            if (auto it = find_overlap_match(desired_duration); it != m_buffer.end()) return it;
            if (auto it = find_fuzzy_match(desired_duration); it != m_buffer.end()) return it;
            return find_best_partial_fit(desired_duration);
        }

        /* Search the buffer for a packet with the right timestamp and spanning the whole current chunk */
        JitterBufferIterator JitterBuffer::find_exact_match(uint32_t desired_duration)
        {
            return std::find_if(m_buffer.begin(), m_buffer.end(), [&](const JitterBufferPacket& item)
                {
                    return item.timestamp == m_nextPlayoutTimestamp &&
                        RtpUtilities::is_timestamp_newer_or_equal(item.timestamp + item.duration,
                            m_nextPlayoutTimestamp + desired_duration);
                });
        }

        /* If no match, try for an "older" packet that still spans (fully) the current chunk */
        JitterBufferIterator JitterBuffer::find_overlap_match(uint32_t desired_duration)
        {
            return std::find_if(m_buffer.begin(), m_buffer.end(), [&](const JitterBufferPacket& item)
                {
                    return RtpUtilities::is_timestamp_older_or_equal(item.timestamp, m_nextPlayoutTimestamp) &&
                        RtpUtilities::is_timestamp_newer_or_equal(item.timestamp + item.duration,
                            m_nextPlayoutTimestamp + desired_duration);
                });
        }

        /* If still no match, try for an "older" packet that spans part of the current chunk */
        JitterBufferIterator JitterBuffer::find_fuzzy_match(uint32_t desired_duration)
        {
            return std::find_if(m_buffer.begin(), m_buffer.end(), [&](const JitterBufferPacket& item)
                {
                    return RtpUtilities::is_timestamp_older_or_equal(item.timestamp, m_nextPlayoutTimestamp) &&
                        RtpUtilities::is_timestamp_newer(item.timestamp + item.duration, m_nextPlayoutTimestamp);
                });
        }

        /* If still no match, try for earliest packet possible */
        JitterBufferIterator JitterBuffer::find_best_partial_fit(uint32_t desired_duration)
        {
            bool found = false;
            uint32_t best_time = 0;
            int best_duration = 0;
            auto besti = m_buffer.begin();

            for (auto item = m_buffer.begin(); item != m_buffer.end(); ++item)
            {
                /* check if packet starts within current chunk */
                if (RtpUtilities::is_timestamp_older(item->timestamp, m_nextPlayoutTimestamp + desired_duration) &&
                    RtpUtilities::is_timestamp_newer_or_equal(item->timestamp, m_nextPlayoutTimestamp))
                {

                    if (!found || RtpUtilities::is_timestamp_older(item->timestamp, best_time) ||
                        (item->timestamp == best_time && RtpUtilities::is_timestamp_newer(item->duration, best_duration)))
                    {
                        best_time = item->timestamp;
                        best_duration = item->duration;
                        besti = item;
                        found = true;
                    }
                }
            }

            return found ? besti : m_buffer.end();
        }

        void JitterBuffer::process_selected_packet(JitterBufferPacket& packet, 
            std::deque<JitterBufferPacket>::iterator remove_packet, uint32_t desired_duration)
        {
            m_consecutiveLostPacketsCount = 0;

            if (remove_packet->arrival != 0) //On-time packets - record arrival, update on playout
            {
                /* For packets that arrive in time, we don’t yet know how “early” they are until we actually go to play them. 
                By storing arrival = m_nextRetrievalDeadline, we remember exactly when we could have first used it. 
                Only at playout we compute the difference (timestamp – arrival) to see the true negative (early) or small positive (slightly late) jitter*/
                update_timings(static_cast<int>(remove_packet->timestamp) -
                    static_cast<int>(remove_packet->arrival) - m_arrivalTolerance);
            }

            m_lastReturnedTimestamp = remove_packet->timestamp;
            m_lastReturnedSequenceNumber = remove_packet->sequence_number;
            /* Point to the end of the current packet */
            m_nextPlayoutTimestamp = remove_packet->timestamp + remove_packet->duration;
            m_applicationBufferedTime = remove_packet->duration - desired_duration;

            packet = std::move(*remove_packet);
            m_buffer.erase(remove_packet);
        }

        JitterBuffer::StatusType JitterBuffer::handle_packet_loss(JitterBufferPacket& packet, uint32_t desired_duration)
        {
            StatusType status; 

            m_consecutiveLostPacketsCount++;
            /* Should we force an increase in the buffer or just do normal interpolation? */
            int16_t opt = compute_optimal_delay();
            const bool insertion = (opt < 0);
            uint32_t conceal_duration;

            if (insertion) /* Need to increase buffering */
            {
                conceal_duration = -opt;
                /* Shift histogram to compensate */
                shift_timings(conceal_duration);
                status = JITTER_BUFFER_INSERTION;
                /* Don't move the m_nextPlayoutTimestamp forward */
            }
            else /* Normal packet loss */
            {
                conceal_duration = round_down(desired_duration, m_concealmentUnitSize);
                m_nextPlayoutTimestamp += conceal_duration;
                status = JITTER_BUFFER_MISSING;
            }

            packet.timestamp = m_nextPlayoutTimestamp;
            packet.duration = conceal_duration;
            packet.sequence_number = m_lastReturnedSequenceNumber++;
            packet.data = m_concealer->get_packet(packet.sequence_number, packet.timestamp, packet.duration);
            packet.rtp_obj = std::make_shared<PacketParser::RtpPacket>(*packet.data);
            m_applicationBufferedTime = static_cast<int>(packet.duration) - static_cast<int>(desired_duration);

            return status;
        }

        int JitterBuffer::round_down(int value, int step)
        {
            return (value < 0)
                ? ((value - step + 1) / step) * step
                : (value / step) * step;
        }

        void JitterBuffer::reset()
        {
            m_buffer.clear();
            m_nextPlayoutTimestamp = 0;
            m_nextRetrievalDeadline = 0;
            m_isResetPending = true;
            m_consecutiveLostPacketsCount = 0;
            m_applicationBufferedTime = 0;
            m_latencyTradeoff = DEFAULT_TRADEOFF;
            m_lastReturnedSequenceNumber = 0;
            m_arrivalTolerance = 0;

            for (size_t i = 0; i < m_internalTimingHistories.size(); i++)
            {
                m_internalTimingHistories[i] = TimingHistory();
                m_timingHistoriesPtrs[i] = &m_internalTimingHistories[i];
            }
        }

        std::ostream& operator<<(std::ostream& os, const JitterBuffer& jb)
        {
            os << "JitterBuffer Status:\n";
            os << "-------------------------\n";
            os << "Next Playout Timestamp: " << jb.next_playout_timestamp() << " ms\n";
            os << "Last Returned Timestamp: " << jb.last_returned_timestamp() << " ms\n";
            os << "Next Retrieval Deadline: " << jb.next_retrieval_deadline() << " ms\n";
            os << "Application Buffered Time: " << jb.application_buffered_time() << " ms\n";
            os << "Delay Adjustment Step: " << jb.delay_adjustment_step() << " ms\n";
            os << "Concealment Unit Size: " << jb.concealment_unit_size() << " ms\n";
            os << "Is Reset Pending: " << (jb.is_reset_pending() ? "Yes" : "No") << "\n";
            os << "Interpolation Requested: " << jb.interpolation_requested() << " ms\n";
            os << "Late Packet Window Duration: " << jb.late_packet_window_duration() << " ms\n";
            os << "Late Packet Subwindow Duration: " << jb.late_packet_subwindow_duration() << " ms\n";
            os << "Max Late Packet Rate: " << jb.maximum_late_packet_rate() << " %\n";
            os << "Latency Tradeoff: " << jb.latency_tradeoff() << "\n";
            os << "Consecutive Lost Packets: " << jb.consecutive_lost_packets_count() << "\n";
            os << "Last Returned Sequence Number: " << jb.last_returned_sequence_number() << "\n";
            os << "-------------------------\n";
            return os;
        }
	}
}