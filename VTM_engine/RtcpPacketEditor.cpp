#include "RtcpPacketEditor.h"
#include "Logger.h"

namespace VTM
{
	namespace PacketHandler
	{
        void RtcpPacketEditor::update_sender_report(std::vector<uint8_t>& rtcp_packet, const PacketParser::RtcpCompoundPacket& rtcp_obj, const Qos::TxStatistics& stats)
        {
            const uint32_t bytes_sent = static_cast<uint32_t>(stats.bytes());

            size_t offset = 0;
            const auto& compound = rtcp_obj.compound_packet();

            for (const auto& packet : compound)
            {
                if (packet.type() == PacketParser::RtcpPacket::RtcpType::SR)
                {
                    rtcp_packet[offset + 24] = static_cast<uint8_t>((bytes_sent >> 24) & 0xFF);
                    rtcp_packet[offset + 25] = static_cast<uint8_t>((bytes_sent >> 16) & 0xFF);
                    rtcp_packet[offset + 26] = static_cast<uint8_t>((bytes_sent >> 8) & 0xFF);
                    rtcp_packet[offset + 27] = static_cast<uint8_t>(bytes_sent & 0xFF);

                    LOG_DEBUG(std::format("Updated RTCP SR with bytes_sent={}", bytes_sent));
                }

                offset += packet.packet_length();
            }
        }
	}
}