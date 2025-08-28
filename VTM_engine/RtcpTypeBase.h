#ifndef RTCP_TYPE_BASE_H
#define RTCP_TYPE_BASE_H

#include <iostream>
#include <span>
#include <vector>
#include "Utils.h"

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
				uint32_t total_lost : 24;      // Total number of packets lost
				uint32_t last_seq;        // Extended last sequence number received
				uint32_t jitter;          // Interarrival jitter
				uint32_t last_SR_time;    // Last SR time
				uint32_t delay_since_SR;  // Delay since last SR packet

				BlockReport(std::span<const uint8_t> buffer)
					: ssrc(Utils::read_uint32(buffer, 0)),
					fraction_lost(buffer[4]),
					total_lost(Utils::read_uint24(buffer, 5)),
					last_seq(Utils::read_uint32(buffer, 8)),
					jitter(Utils::read_uint32(buffer, 12)),
					last_SR_time(Utils::read_uint32(buffer, 16)),
					delay_since_SR(Utils::read_uint32(buffer, 20))
				{

				}
			};

			bool flag() const noexcept { return flag_; }

		protected:
			RtcpTypeBase() noexcept = default;
			virtual ~RtcpTypeBase() noexcept = default;

			std::vector<BlockReport> make_block_reports(std::span<const uint8_t> blocks_info_view, uint32_t count);

			bool flag_ = true;
		};
	}
}


#endif // !RTCP_TYPE_BASE_H
