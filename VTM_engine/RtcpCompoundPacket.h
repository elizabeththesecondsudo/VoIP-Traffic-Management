#ifndef RTCP_H
#define RTCP_H

#include "RtcpPacket.h"

namespace VTM
{
	namespace PacketParser
	{
		class RtcpCompoundPacket
		{
		public:
			RtcpCompoundPacket(std::span<const uint8_t> packet);
			~RtcpCompoundPacket() noexcept = default;

			const std::vector<RtcpPacket>& compound_packet() const noexcept { return rtcp_compound_packet_; }
			bool is_packet_compund_rtcp() const noexcept { return is_compound_rtcp_; }

			friend std::ostream& operator<<(std::ostream&, const RtcpCompoundPacket&);

		private:
			void clear() noexcept;
			bool check_packet_structure(std::span<const uint8_t> packet);
			void parse_rtcp_compound(std::span<const uint8_t> packet);

			std::vector<RtcpPacket> rtcp_compound_packet_;    // Collection of RTCP packets
			bool is_compound_rtcp_;                     // Flag indicating whether the packet is RTCP
		};
	}
}

#endif // !RTCP_H
