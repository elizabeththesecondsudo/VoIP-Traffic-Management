#include "Rtcp.h"
#include "Logger.h"
#include "Rtp.h"

namespace VTM
{
    namespace PacketParser
    {
        RtcpCompoundPacket::RtcpCompoundPacket(const std::vector<uint8_t>& packet)
        {
            m_rtcpCompoundPacket.clear();
            m_isCompoundRtcp = check_packet_structure(packet);
            if (m_isCompoundRtcp)
                parse_rtcp_compound(packet);    
        }

        bool RtcpCompoundPacket::check_packet_structure(const std::vector<uint8_t>& packet)
        {
            if (packet.size() < RtcpPacket::RTCP_COMMON_HEADER_SIZE)
            {
                return false;
            }

            uint8_t first_packet_padding = (packet[0] >> 5) & 0x01;
            uint8_t first_packet_type = packet[1];
            /*The payload type field of the first RTCP packet in a compound packet must be equal to SR or RR.*/
            /*The padding bit (P) should be zero for the first packet of a compound RTCP packet*/
            if (first_packet_padding || (first_packet_type != RtcpPacket::SR && first_packet_type != RtcpPacket::RR))
            {
                return false;
            }

            size_t offset = 0;
            int packet_count = 0;

            do
            {
                if (packet.size() - offset < RtcpPacket::RTCP_COMMON_HEADER_SIZE)
                {
                    return false;
                }

                uint8_t packet_version = (packet[offset] >> 6) & 0x03;
                uint8_t packet_type = packet[offset + 1];
                uint16_t length_field = (packet[offset + 2] << 8) | packet[offset + 3];
                size_t packet_length = (static_cast<size_t>(length_field + 1)) * sizeof(uint32_t);
                
                if (packet_version != RtpPacket::RTP_VERSION || /*RTP version field must equal 2.*/
                    (packet.size() - offset < packet_length) || 
                    (packet_type < RtcpPacket::SR || packet_type > RtcpPacket::APP))
                {
                    return false;
                }

                offset += packet_length;
                packet_count++;

            }while (offset < packet.size());
            /*The length fields of the individual RTCP packets must add up to the overall length of the compound RTCP packet as received.*/
            if (offset != packet.size())
            {
                return false;
            }

            m_rtcpCompoundPacket.reserve(packet_count);
            return true;
        }

        void RtcpCompoundPacket::parse_rtcp_compound(const std::vector<uint8_t>& packet)
        {
            size_t offset = 0;
            while (offset < packet.size() && m_isCompoundRtcp)
            {
                uint16_t length_field = (packet[offset + 2] << 8) | packet[offset + 3];
                size_t packet_length = (static_cast<size_t>(length_field + 1)) * sizeof(uint32_t);
                std::span<const uint8_t> rtcpPacket(packet.begin() + offset, packet_length);
                RtcpPacket RtcpPacket(rtcpPacket);

                if (!RtcpPacket.is_packet_rtcp())
                {
                    clear();
                    break;
                }

                offset += RtcpPacket.packet_length();
                m_rtcpCompoundPacket.push_back(std::move(RtcpPacket));
            }
        }

        void RtcpCompoundPacket::clear()
        {
            m_rtcpCompoundPacket.clear();
            m_isCompoundRtcp = false;
        }

        std::ostream& operator<<(std::ostream& os, const RtcpCompoundPacket& packet)
        {
            if (!packet.is_packet_compund_rtcp())
            {
                os << "This is not a valid compound RTCP packet.\n";
                return os;
            }
            os << "Compound RTCP Packet (Total " << packet.m_rtcpCompoundPacket.size() << " individual RTCP packets):\n";
            for (size_t i = 0; i < packet.m_rtcpCompoundPacket.size(); ++i)
            {
                os << "RTCP Packet #" << (i + 1) << ":\n";
                os << packet.m_rtcpCompoundPacket[i] << "\n";
            }

            return os;
        }
    }
}

