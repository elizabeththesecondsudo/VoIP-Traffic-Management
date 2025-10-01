#include "RtcpCompoundPacket.h"
#include "Logger.h"
#include "Rtp.h"
#include "Utils.h"

namespace VTM
{
    namespace PacketParser
    {
        std::expected<RtcpCompoundPacket, RtcpParsingError> RtcpCompoundPacketParser::Parse(std::span<const uint8_t> buffer)
        {
            RtcpCompoundPacket packet;

            if (buffer.size() < RtcpPacket::kRtcpCommonHeaderSize)
            {
                return std::unexpected(RtcpParsingError(RtcpParsingErrorCode::TooSmallForHeader));
            }

            return ValidateFirstRtcpPacket(buffer)
                .and_then([&]() { return ValidateCompoundStructure(buffer); })
                .and_then([&](size_t count) 
                {
                    packet.rtcp_compound_packet_.reserve(count);
                    return ParseCompoundPackets(packet, buffer);
                })
                .transform([&]() { return packet; });
        }

        std::expected<void, RtcpParsingError> RtcpCompoundPacketParser::ValidateFirstRtcpPacket(std::span<const uint8_t> buffer)
        {
            const uint8_t first_byte = buffer[0];
            const uint8_t first_packet_padding = (first_byte >> 5) & 0x01;
            const uint8_t first_packet_type = buffer[1];

            // First RTCP packet must be SR or RR, and must not use padding
            if (first_packet_padding)
            {
                return std::unexpected(RtcpParsingError(RtcpParsingErrorCode::FirstPacketHasPadding));
            }

            if (first_packet_type != static_cast<uint8_t>(RtcpPacket::RtcpType::Sr) && 
                first_packet_type != static_cast<uint8_t>(RtcpPacket::RtcpType::Rr))
            {
                return std::unexpected(RtcpParsingError(RtcpParsingErrorCode::FirstPacketNotSrOrRr));
            }

            return {};
        }

        std::expected<size_t, RtcpParsingError> RtcpCompoundPacketParser::ValidateCompoundStructure(std::span<const uint8_t> buffer)
        {
            size_t offset = 0;
            size_t valid_packets_count = 0;

            while (offset + RtcpPacket::kRtcpCommonHeaderSize <= buffer.size())
            {
                const uint8_t version = (buffer[offset] >> 6) & 0x03;
                const uint8_t type = buffer[offset + 1];
                const uint16_t length_field = Utils::ReadUint16(buffer, offset + 2);
                const size_t packet_length = (static_cast<size_t>(length_field) + 1) * sizeof(uint32_t);

                if (version != RtpPacket::kRtpVersion)
                {
                    return std::unexpected(RtcpParsingError(RtcpParsingErrorCode::InvalidVersion));
                }

                if (type < static_cast<uint8_t>(RtcpPacket::RtcpType::Sr) || type > static_cast<uint8_t>(RtcpPacket::RtcpType::App))
                {
                    return std::unexpected(RtcpParsingError(RtcpParsingErrorCode::InvalidPacketType));
                }

                if (offset + packet_length > buffer.size())
                {
                    return std::unexpected(RtcpParsingError(RtcpParsingErrorCode::PacketTooLong));
                }

                offset += packet_length;
                ++valid_packets_count;
            }

            if (offset != buffer.size())
            {
                return std::unexpected(RtcpParsingError(RtcpParsingErrorCode::TrailingDataAfterLastPacket));
            }

            return valid_packets_count;
        }

        std::expected<void, RtcpParsingError> RtcpCompoundPacketParser::ParseCompoundPackets(RtcpCompoundPacket& packet, std::span<const uint8_t> buffer)
        {
            size_t offset = 0;

            while (offset < buffer.size())
            {
                uint16_t length_field = Utils::ReadUint16(buffer, offset + 2);
                size_t packet_length = (static_cast<size_t>(length_field + 1)) * sizeof(uint32_t);
                auto rtcp_packet_view = buffer.subspan(offset, packet_length);
                auto result = RtcpPacketParser::Parse(rtcp_packet_view);
                if (!result)
                {
                    return std::unexpected(result.error());
                }
                packet.rtcp_compound_packet_.push_back(*result);
                offset += packet_length;
            }

            return {};
        }

        std::ostream& operator<<(std::ostream& os, const RtcpCompoundPacket& packet)
        {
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