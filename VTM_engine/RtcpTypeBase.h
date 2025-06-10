#ifndef RTCP_TYPE_BASE_H
#define RTCP_TYPE_BASE_H
#include <iostream>
#include <span>

namespace VTM
{
	namespace PacketParser
	{
		class RtcpTypeBase
		{
		public:
			struct BlockReport
			{
				uint32_t ssrc;            // SSRC of the source being reported
				uint8_t fraction_lost;    // Fraction of packets lost
				uint32_t total_lost;      // Total number of packets lost
				uint32_t last_seq;        // Extended last sequence number received
				uint32_t jitter;          // Interarrival jitter
				uint32_t last_SR_time;    // Last SR time
				uint32_t delay_since_SR;  // Delay since last SR packet
			};

			bool flag() const { return m_flag; }

		protected:
			RtcpTypeBase() :m_flag(true) {}
			virtual ~RtcpTypeBase() = default;

			static void make_block_report(BlockReport&, std::span<const uint8_t>);

			bool m_flag;
		};
	}
}


#endif // !RTCP_TYPE_BASE_H
