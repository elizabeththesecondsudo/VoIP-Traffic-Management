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
            // === Constants ===
            static constexpr inline size_t kTimingHistoryCount = 3;
            static constexpr inline size_t kTopDelay = 40;

        public:
            // === Lifecycle ===
            DelayEstimator(int delay_step_ts) noexcept;
            ~DelayEstimator() noexcept = default;

        public:
            // === Public API ===
            int16_t ComputeOptimalDelay() noexcept;
            void RecordPacketTiming(int timing) noexcept;
            void AdjustAllTimings(int16_t amount) noexcept;
            void Reset() noexcept;

        public:
            // === Configuration ===
            void SetStepDelay(int delay_step_ts) noexcept;
            void SetWindowsDuration(int max_late_rate) noexcept;

        public:
            // === Accessors ===
            int LatePacketWindowDuration() const noexcept { return late_packet_window_duration_; }
            int LatePacketSubwindowDuration() const noexcept { return late_packet_subwindow_duration_; }
            int LatencyCostFactor() const noexcept { return latency_cost_factor_; }
            int DelayStep() const noexcept { return delay_step_ts_; }

        private:
            // === Internal computation ===
            std::pair<int, int> SelectLatestFromHistories(const std::array<size_t, kTimingHistoryCount>& positions) const noexcept;
            static int ComputeCost(int latest, float penalty_factor, int late_packet_count) noexcept;
            static std::pair<bool, int> ApplyPenaltyHysteresis(int latest, bool penalty_applied, int late_packet_count) noexcept;

        private:
            // === Internal state ===
            DelayHistogram delay_histogram_;
            int late_packet_window_duration_ = 0;
            int late_packet_subwindow_duration_ = 0;
            int latency_cost_factor_ = 0;
            int delay_step_ts_ = 0;
        };
    }
}

#endif // DELAY_ESTIMATOR_H
