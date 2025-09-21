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
                    Utils::write_uint32(std::span<uint8_t>(rtcp_packet).subspan(offset + 24), 0, bytes_sent);
                    LOG_DEBUG(std::format("Updated RTCP SR with bytes_sent={}", bytes_sent));
                }

                offset += packet.packet_length();
            }
        }
	}
}