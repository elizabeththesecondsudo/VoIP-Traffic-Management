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
            // === Constants ===
            static constexpr inline size_t kTimingHistoryCount = 3;

        public:
            // === Lifecycle ===
            DelayHistogram() noexcept;
            ~DelayHistogram() noexcept = default;

        public:
            // === Public API ===
            TimingHistory* operator[](size_t index) noexcept;
            const TimingHistory* operator[](size_t index) const noexcept;
            TimingHistory* Front() noexcept;
            void Rotate() noexcept;
            void Reset() noexcept;
            size_t TotalTimings() const noexcept;

        private:
            // === Internal state ===
            std::array<TimingHistory, kTimingHistoryCount> histories_storage_;
            std::array<TimingHistory*, kTimingHistoryCount> history_views_;
        };
    }
}

#endif // DELAY_HISTOGRAM_H
