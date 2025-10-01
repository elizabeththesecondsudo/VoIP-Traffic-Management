#include "RtpPacketEditor.h"
#include "Logger.h"

namespace VTM
{
	namespace PacketHandler
	{
        void RtpPacketEditor::ReplacePayload(std::vector<uint8_t>& packet, const PacketParser::RtpPacket& rtp, const std::vector<uint8_t>& new_payload)
        {
            auto start = packet.begin() + rtp.Metadata().payload_offset;
            auto end = packet.end() - rtp.Metadata().padding_bytes;

            packet.erase(start, end);

            packet.insert(packet.begin() + rtp.Metadata().payload_offset, new_payload.begin(), new_payload.end());

            LOG_DEBUG(std::format("Replaced RTP payload with {} bytes", new_payload.size()));
        }

        void RtpPacketEditor::UpdatePayloadType(std::vector<uint8_t>& packet, uint8_t payload_type, uint8_t marker) noexcept
        {
            if (packet.size() < 2)
            {
                return;
            }
            packet[1] = (marker << 7) | (payload_type & 0x7F);

            LOG_DEBUG(std::format("Updated RTP payload type to {}", payload_type));
        }
	}
}