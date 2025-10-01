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
			// === Public API ===
			static void UpdateSenderReport(std::vector<uint8_t>& rtcp_packet, const PacketParser::RtcpCompoundPacket& rtcp_obj, const Qos::TxStatistics& stats);
		};
	}
}

#endif // !RTCP_PACKET_EDITOR_H
