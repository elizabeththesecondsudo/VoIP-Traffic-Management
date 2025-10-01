#include "DelayHistogram.h"
#include <algorithm> 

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

        TimingHistory* DelayHistogram::Front() noexcept
        {
            return history_views_[0];
        }

        void DelayHistogram::Rotate() noexcept
        {
            // Move the last (oldest) view to the front
            std::rotate(history_views_.begin(), std::prev(history_views_.end()), history_views_.end());
            // Reset the new "front" history so it starts fresh
            history_views_[0]->Reset();
        }

        void DelayHistogram::Reset() noexcept
        {
            for (size_t i = 0; i < kTimingHistoryCount; ++i)
            {
                histories_storage_[i].Reset();
                history_views_[i] = &histories_storage_[i];
            }
        }

        size_t DelayHistogram::TotalTimings() const noexcept
        {
            size_t sum = 0;

            for (const auto& history : histories_storage_)
            {
                sum += history.TotalTimingsObserved();
            }

            return sum;
        }
    }
}
