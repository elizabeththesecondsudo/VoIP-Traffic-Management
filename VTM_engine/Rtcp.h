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
			RtcpCompoundPacket(const std::vector<uint8_t>&);
			~RtcpCompoundPacket() = default;

			const std::vector<RtcpPacket>& get_compound() const { return m_rtcpCompoundPacket; }
			bool is_packet_compund_rtcp() const { return m_isCompoundRtcp; }
			friend std::ostream& operator<<(std::ostream&, const RtcpCompoundPacket&);

		private:
			std::vector<RtcpPacket> m_rtcpCompoundPacket;    // Collection of RTCP packets
			bool m_isCompoundRtcp;                     // Flag indicating whether the packet is RTCP

			void clear();
			bool check_packet_structure(const std::vector<uint8_t>&);
			void parse_rtcp_compound(const std::vector<uint8_t>&);
		};
	}
}



#endif // !RTCP_H
