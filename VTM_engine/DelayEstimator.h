#ifndef DELAY_ESTIMATOR_H
#define DELAY_ESTIMATOR_H

#include <utility>
#include "DelayHistogram.h"

namespace VTM
{
	namespace PacketHandler
	{
		class DelayEstimator
		{
		public:
			static constexpr size_t kTimingHistoryCount = DelayHistogram::kTimingHistoryCount;
			static constexpr size_t kTopDelay = 40;

			DelayEstimator(int delay_step_ts) noexcept;
			~DelayEstimator() noexcept = default;
			int16_t compute_optimal_delay() noexcept;
			void record_packet_timing(int timing) noexcept;
			void adjust_all_timings(int16_t amount) noexcept;
			void reset() noexcept;
			void set_step_delay(int delay_step_ts_) noexcept;
			void set_windows_duration(int max_late_rate) noexcept;
			int late_packet_window_duration() const noexcept { return late_packet_window_duration_; }
			int late_packet_subwindow_duration() const noexcept { return late_packet_subwindow_duration_; }
			int latency_cost_factor() const noexcept { return latency_cost_factor_; }
			int delay_step_ts() const noexcept { return delay_step_ts_; }

		private:
			int compute_cost(int latest, float penalty_factor, int late_packet_count) const noexcept;
			std::pair<int, int> select_latest_from_histories(const std::array<size_t, kTimingHistoryCount>& positions) const noexcept;
			std::pair<bool, int> apply_penalty_hysteresis(int latest, bool penalty_applied, int late_packet_count) const noexcept;

			DelayHistogram delay_histogram_;
			int late_packet_window_duration_ = 0;
			int late_packet_subwindow_duration_ = 0;
			int latency_cost_factor_ = 0;
			int delay_step_ts_ = 0;
		};
	}
}

#endif // !DELAY_ESTIMATOR_H
