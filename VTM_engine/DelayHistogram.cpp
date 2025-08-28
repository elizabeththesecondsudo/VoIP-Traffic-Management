#include "DelayHistogram.h"
#include <algorithm> 
#include <iostream>

namespace VTM
{
    namespace PacketHandler
    {
        DelayHistogram::DelayHistogram() noexcept
        {
            for (size_t i = 0; i < kTimingHistoryCount; ++i)
            {
                history_views_[i] = &histories_storage_[i];
            }
        }

        TimingHistory* DelayHistogram::operator[](size_t i) noexcept
        {
            return history_views_[i];
        }

        const TimingHistory* DelayHistogram::operator[](size_t i) const noexcept
        {
            return history_views_[i];
        }

        TimingHistory* DelayHistogram::front() noexcept
        {
            return history_views_[0];
        }

        void DelayHistogram::rotate() noexcept
        {
            // Move the last (oldest) view to the front
            std::rotate(history_views_.begin(), std::prev(history_views_.end()), history_views_.end());
            // Reset the new "front" history so it starts fresh
            history_views_[0]->reset();
        }

        void DelayHistogram::reset() noexcept
        {
            for (size_t i = 0; i < kTimingHistoryCount; ++i)
            {
                histories_storage_[i].reset();
                history_views_[i] = &histories_storage_[i];
            }
        }

        size_t DelayHistogram::total_timings() const noexcept
        {
            size_t sum = 0;

            for (const auto& history : histories_storage_)
            {
                sum += history.total_timings_observed();
            }

            return sum;
        }
    }
}
