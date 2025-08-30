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
			TimingHistory() noexcept;
			~TimingHistory() noexcept = default;

			void reset() noexcept;
			void record_timing(int16_t timing);
			void shift_timings(int16_t amount) noexcept;

			size_t total_timings_observed() const noexcept { return total_timings_observed_; }
			const std::deque<int>& timings() const noexcept { return timings_; }

		private:
			size_t total_timings_observed_; //Number of packet timings we got (including those we discarded)
			std::deque<int> timings_; // Sorted list of all the timings
		};
	}
}

#endif // !TIMING_BUFFER_H
