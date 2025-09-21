#include "DelayEstimator.h"
#include "Logger.h"
#include "Utils.h"
#include <algorithm>

namespace VTM
{
	namespace PacketHandler
	{
        DelayEstimator::DelayEstimator(int delay_step_ts) noexcept
            :delay_step_ts_(delay_step_ts)
        {
            set_step_delay(delay_step_ts);
            reset();
        }

		int16_t DelayEstimator::compute_optimal_delay() noexcept
		{
            /* Number of packet timings we have received (including those we didn't keep) */
            const size_t total_count = delay_histogram_.total_timings();
            if (total_count == 0) return 0;

            const float penalty_factor = static_cast<float>(latency_cost_factor_ * late_packet_window_duration_) / total_count; //Compute cost for one lost packet
            std::array<size_t, kTimingHistoryCount> positions = { 0 };
            int best_delay = 0;
            int worst_delay = 0;
            int best_cost = std::numeric_limits<int>::max();
            int16_t optimal_delay = 0;
            int late_packet_count = 0;
            bool penalty_applied = false;

            for (size_t round = 0; round < kTopDelay; ++round)
            {
                auto [latest, best_history] = select_latest_from_histories(positions);

                if (best_history < 0) break;

                if (round == 0) worst_delay = latest;

                best_delay = latest;

                latest = Utils::round_down(latest, delay_step_ts_);
                ++positions[best_history];
 
                const int cost = compute_cost(latest, penalty_factor, late_packet_count);
                if (cost < best_cost)
                {
                    best_cost = cost;
                    optimal_delay = static_cast<int16_t>(latest);
                }
                /* For the next timing we will consider, there will be one more late packet to count */
                ++late_packet_count;

                auto [new_penalty_applied, new_late_packet_count] = apply_penalty_hysteresis(latest, penalty_applied, late_packet_count);
                penalty_applied = new_penalty_applied;
                late_packet_count = new_late_packet_count;
            }

            const int delay_range = best_delay - worst_delay;
            // Increase the penalty factor proportionally to jitter variability
            latency_cost_factor_ = 1 + delay_range / kTopDelay;

            if (total_count < kTopDelay && optimal_delay > 0) return 0;

            return optimal_delay;
		}

        void DelayEstimator::record_packet_timing(int timing) noexcept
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

        void DelayEstimator::adjust_all_timings(int16_t amount) noexcept
        {
            /*Compensate all timings when we do an adjustment of the buffering */
            for (size_t i = 0; i < kTimingHistoryCount; ++i)
            {
                delay_histogram_[i]->shift_timings(amount);
            }
        }

        void DelayEstimator::set_step_delay(int delay_step_ts) noexcept
        {
            delay_step_ts_ = delay_step_ts;
        }

        void DelayEstimator::set_windows_duration(int max_late_rate) noexcept
        {
            if (max_late_rate <= 0) return;
            late_packet_window_duration_ = 100 * kTopDelay / max_late_rate;
            late_packet_subwindow_duration_ = late_packet_window_duration_ / kTimingHistoryCount;
        }

        void DelayEstimator::reset() noexcept
        {
            constexpr int kDefaultTradeoff = 1;

            delay_histogram_.reset();
            latency_cost_factor_ = kDefaultTradeoff;
        }

        int DelayEstimator::compute_cost(int latest, float penalty_factor, int late_packet_count) const noexcept
        {
            /* Actual cost function that tells us how bad using this delay would be
            *Cost = latency + penalty for packets arriving too late
            */
            return -latest + static_cast<int>(penalty_factor * late_packet_count); //Introduce cost inflation to discourage delay increase
        }

        std::pair<int, int> DelayEstimator::select_latest_from_histories(const std::array<size_t, kTimingHistoryCount>& positions) const noexcept
        {
            int latest = static_cast<int>(std::numeric_limits<int16_t>::max());
            int best_history = -1;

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

            return { latest, best_history };
        }

        std::pair<bool, int> DelayEstimator::apply_penalty_hysteresis(int latest, bool penalty_applied, int late_packet_count) const noexcept
        {
            constexpr int kPenalty = 4;
            /* penalty if we're going to increase the amount of late packets (hysteresis) */
            if (latest >= 0 && !penalty_applied)
            {
                penalty_applied = true;
                late_packet_count += kPenalty; //Introduce cost inflation to discourage delay increase
            }

            return { penalty_applied, late_packet_count };
        }
	}
}