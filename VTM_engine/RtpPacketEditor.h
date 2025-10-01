#ifndef RTP_PACKET_EDITOR_H
#define RTP_PACKET_EDITOR_H

#include <vector>
#include <cstdint>
#include "Rtp.h"

namespace VTM
{
	namespace PacketHandler
	{
        class RtpPacketEditor
        {
        public:
            // === Public API ===
            static void ReplacePayload(std::vector<uint8_t>& packet, const PacketParser::RtpPacket& rtp, const std::vector<uint8_t>& new_payload);
            static void UpdatePayloadType(std::vector<uint8_t>& packet, uint8_t payload_type, uint8_t marker) noexcept;
        };
	}
}

#endif // !RTP_PACKET_EDITOR_H
