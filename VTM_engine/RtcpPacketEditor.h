#ifndef RTCP_PACKET_EDITOR_H
#define RTCP_PACKET_EDITOR_H

#include <vector>
#include <cstdint>
#include "RtcpCompoundPacket.h"
#include "TxStatistics.h"

namespace VTM
{
	namespace PacketHandler
	{
		class RtcpPacketEditor
		{
		public:
			static void update_sender_report(
				std::vector<uint8_t>& rtcp_packet,
				const PacketParser::RtcpCompoundPacket& rtcp_obj,
				const Qos::TxStatistics& stats);
		};
	}
}

#endif // !RTCP_PACKET_EDITOR_H
