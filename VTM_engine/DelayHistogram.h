#ifndef DELAY_HISTOGRAM_H
#define DELAY_HISTOGRAM_H

#include <array>
#include <cstddef>
#include "TimingHistory.h"

namespace VTM
{
    namespace PacketHandler
    {
        class DelayHistogram
        {
        public:
            static constexpr size_t kTimingHistoryCount = 3;

            DelayHistogram() noexcept;
            ~DelayHistogram() noexcept = default;

            TimingHistory* operator[](size_t i) noexcept;
            const TimingHistory* operator[](size_t i) const noexcept;

            TimingHistory* front() noexcept;
            void rotate() noexcept;
            void reset() noexcept;
            size_t total_timings() const noexcept;

        private:
            std::array<TimingHistory, kTimingHistoryCount> histories_storage_; 
            std::array<TimingHistory*, kTimingHistoryCount> history_views_;    
        };
    }
}

#endif // DELAY_HISTOGRAM_H
