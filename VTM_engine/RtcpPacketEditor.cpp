#include "RtcpPacketEditor.h"
#include "Logger.h"

namespace VTM
{
	namespace PacketHandler
	{
        void RtcpPacketEditor::UpdateSenderReport(std::vector<uint8_t>& rtcp_packet, const PacketParser::RtcpCompoundPacket& rtcp_obj, const Qos::TxStatistics& stats)
        {
            const uint32_t bytes_sent = static_cast<uint32_t>(stats.Bytes());
            size_t offset = 0;
            const auto& compound = rtcp_obj.CompoundPacket();

            for (const auto& packet : compound)
            {
                std::visit([&](const auto& pkt)
                    {
                        using T = std::decay_t<decltype(pkt)>;
                        if constexpr (std::is_same_v<T, PacketParser::RtcpSenderReport>)
                        {
                            Utils::WriteUint32(std::span<uint8_t>(rtcp_packet).subspan(offset + 24), 0, bytes_sent);
                            LOG_DEBUG(std::format("Updated RTCP SR with bytes_sent={}", bytes_sent));
                        }
                    }, packet.TypeInfo());

                offset += packet.Metadata().length_bytes;
            }
        }

	}
}