#include "TimingHistory.h"
#include <algorithm>

namespace VTM
{
	namespace PacketHandler
	{
		TimingHistory::TimingHistory() noexcept
		{
			Reset();
		}

		void TimingHistory::Reset() noexcept
		{
			total_timings_observed_ = 0;
			timings_.clear();
		}

		void TimingHistory::RecordTiming(int16_t timing)
		{
			constexpr size_t kWindowCapacity = 40;

			++total_timings_observed_;
			/* Discard packet that won't make it into the list because they're too early */
			if (timings_.size() >= kWindowCapacity && timing >= timings_.back()) return;

			auto position = std::lower_bound(timings_.begin(), timings_.end(), timing, std::greater<int16_t>());

			if (timings_.size() == kWindowCapacity)
			{
				timings_.pop_back();
			}

			timings_.insert(position, timing);
		}

		void TimingHistory::ShiftTimings(int16_t amount) noexcept
		{
			std::transform(timings_.begin(), timings_.end(), timings_.begin(),
				[=](int timing) -> int { return timing + amount; });
		}
	}
}
