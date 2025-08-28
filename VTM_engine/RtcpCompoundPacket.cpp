#include "RtcpCompoundPacket.h"
#include "Logger.h"
#include "Rtp.h"
#include "Utils.h"

namespace VTM
{
    namespace PacketParser
    {
        RtcpCompoundPacket::RtcpCompoundPacket(std::span<const uint8_t> packet)
        {
            rtcp_compound_packet_.clear();
            is_compound_rtcp_ = check_packet_structure(packet);
            if (is_compound_rtcp_) parse_rtcp_compound(packet);
        }

        bool RtcpCompoundPacket::check_packet_structure(std::span<const uint8_t> packet)
        {
            using RtcpType = RtcpPacket::RtcpType;
            constexpr size_t kMinRtcpPacketSize = RtcpPacket::kRtcpCommonHeaderSize;

            if (packet.size() < kMinRtcpPacketSize) 
            {
                LOG_ERROR("Packet too small to be a valid RTCP packet.");
                return false;
            }

            const uint8_t first_byte = packet[0];
            const uint8_t first_packet_padding = (first_byte >> 5) & 0x01;
            const uint8_t first_packet_type = packet[1];

            // First RTCP packet must be SR or RR, and must not use padding
            if (first_packet_padding) 
            {
                LOG_ERROR("First RTCP packet has padding set. Invalid for compound.");
                return false;
            }
            if (first_packet_type != static_cast<uint8_t>(RtcpType::SR) && first_packet_type != static_cast<uint8_t>(RtcpType::RR)) 
            {
                LOG_WARNING("First RTCP packet is not SR or RR. Found type: " + std::to_string(first_packet_type));
                return false;
            }

            size_t offset = 0;
            size_t valid_packets = 0;

            while (offset + kMinRtcpPacketSize <= packet.size())
            {
                const uint8_t version = (packet[offset] >> 6) & 0x03;
                const uint8_t type = packet[offset + 1];
                const uint16_t length_field = Utils::read_uint16(packet, offset + 2);
                const size_t packet_length = (static_cast<size_t>(length_field) + 1) * sizeof(uint32_t);

                // Validate RTCP header
                if (version != RtpPacket::kRtpVersion) 
                {
                    LOG_ERROR("Invalid RTCP version: " + std::to_string(version));
                    return false;
                }

                if (type < static_cast<uint8_t>(RtcpType::SR) || type > static_cast<uint8_t>(RtcpType::APP))
                {
                    LOG_ERROR("Invalid RTCP packet type: " + std::to_string(type));
                    return false;
                }                
                
                if (offset + packet_length > packet.size()) 
                {
                    LOG_ERROR("RTCP packet length exceeds buffer. Offset: " + std::to_string(offset) + ", Length: " + std::to_string(packet_length));
                    return false;
                }

                offset += packet_length;
                ++valid_packets;
            }

            // Ensure all bytes were consumed
            if (offset != packet.size()) 
            {
                LOG_ERROR("RTCP packet parsing ended with trailing data. Offset: " + std::to_string(offset) + ", Packet size: " + std::to_string(packet.size()));
                return false;
            }

            LOG_DEBUG("Detected " + std::to_string(valid_packets) + " valid RTCP packets in compound.");
            // Pre-allocate for actual parsing later
            rtcp_compound_packet_.reserve(valid_packets);

            return true;
        }


        void RtcpCompoundPacket::parse_rtcp_compound(std::span<const uint8_t> packet)
        {
            size_t offset = 0;
            size_t packet_index = 0;

            while (offset < packet.size() && is_compound_rtcp_)
            {
                uint16_t length_field = Utils::read_uint16(packet, offset + 2);
                size_t packet_length = (static_cast<size_t>(length_field + 1)) * sizeof(uint32_t);
                auto rtcp_packet_view = packet.subspan(offset, packet_length);
                RtcpPacket rtcp_packet(rtcp_packet_view);

                if (!rtcp_packet.is_packet_rtcp())
                {
                    LOG_ERROR("Failed to parse RTCP packet at index " + std::to_string(packet_index));
                    clear();
                    break;
                }

                LOG_DEBUG("Parsed RTCP packet #" + std::to_string(packet_index) + " of length " + std::to_string(packet_length) + " bytes.");
                offset += rtcp_packet.packet_length();
                rtcp_compound_packet_.push_back(std::move(rtcp_packet));
            }
        }

        void RtcpCompoundPacket::clear() noexcept
        {
            rtcp_compound_packet_.clear();
            is_compound_rtcp_ = false;
        }

        std::ostream& operator<<(std::ostream& os, const RtcpCompoundPacket& packet)
        {
            if (!packet.is_compound_rtcp_)
            {
                os << "This is not a valid compound RTCP packet.\n";
                return os;
            }
            os << "Compound RTCP Packet (Total " << packet.rtcp_compound_packet_.size() << " individual RTCP packets):\n";
            for (size_t i = 0; i < packet.rtcp_compound_packet_.size(); ++i)
            {
                os << "RTCP Packet #" << (i + 1) << ":\n";
                os << packet.rtcp_compound_packet_[i] << "\n";
            }

            return os;
        }
    }
}

