#ifndef TIMING_BUFFER_H
#define TIMING_BUFFER_H
#include <deque>

namespace VTM
{
	namespace packetHandler
	{
		class TimingHistory
		{
		public:
			static constexpr size_t MAX_TIMINGS = 40;

			TimingHistory();
			void add_timing(int16_t);
			void shift_timing(int16_t);
			friend class JitterBuffer;

		private:
			void initialize();

			size_t m_totalTimingCount; //Number of packet timings we got (including those we discarded)
			std::deque<int> m_timings; // Sorted list of all the timings
		};
	}
}

#endif // !TIMING_BUFFER_H
