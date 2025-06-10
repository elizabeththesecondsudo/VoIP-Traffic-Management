#include "TimingHistory.h"
#include <algorithm>

namespace VTM
{
	namespace packetHandler
	{
		TimingHistory::TimingHistory()
		{
			initialize();
		}

		void TimingHistory::initialize()
		{
			m_totalTimingCount = 0;
			m_timings.clear();
		}

		void TimingHistory::add_timing(int16_t timing)
		{
			m_totalTimingCount++;
			/* Discard packet that won't make it into the list because they're too early */
			if (m_timings.size() >= MAX_TIMINGS && timing >= m_timings.back())
				return;

			auto pos = std::lower_bound(m_timings.begin(), m_timings.end(), timing, std::greater<int16_t>());

			if (m_timings.size() == MAX_TIMINGS)
				m_timings.pop_back();

			m_timings.insert(pos, timing);
		}

		void TimingHistory::shift_timing(int16_t amount)
		{
			std::transform(m_timings.begin(), m_timings.end(), m_timings.begin(),
				[amount](int timing) { return timing + amount; });
		}
	}
}
