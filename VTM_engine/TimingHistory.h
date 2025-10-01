#ifndef TIMING_BUFFER_H
#define TIMING_BUFFER_H

#include <deque>

namespace VTM
{
    namespace PacketHandler
    {
        class TimingHistory
        {
        public:
            // === Lifecycle ===
            TimingHistory() noexcept;
            ~TimingHistory() noexcept = default;

        public:
            // === Public API ===
            void Reset() noexcept;
            void RecordTiming(int16_t timing);
            void ShiftTimings(int16_t amount) noexcept;

        public:
            // === Accessors ===
            size_t TotalTimingsObserved() const noexcept { return total_timings_observed_; }
            const std::deque<int>& Timings() const noexcept { return timings_; }

        private:
            // === Internal State ===
            size_t total_timings_observed_ = 0;  // Total packet timings observed (including discarded)
            std::deque<int> timings_;            // Sorted list of all recorded timings
        };
    }
}

#endif // TIMING_BUFFER_H
