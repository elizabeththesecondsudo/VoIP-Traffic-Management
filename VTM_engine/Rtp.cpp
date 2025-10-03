#include "Rtp.h"
#include "RtcpCompoundPacket.h"
#include "Utils.h"
#include "Codec.h"

namespace VTM
{
    namespace PacketParser
    {
        std::expected<RtpPacket, RtpParsingError> RtpParser::Parse(std::span<const uint8_t> buffer)
        {
            RtpPacket packet;

            return ParseBasicHeader(packet, buffer)
                .and_then([&]() { return ParseCsrcList(packet, buffer); })
                .and_then([&]() { return ParseExtension(packet, buffer); })
                .and_then([&]() { return ParsePadding(packet, buffer); })
                .and_then([&]() { return ParsePayload(packet, buffer); })
                .transform([&]() { return packet; });
        }

        std::expected<void, RtpParsingError> RtpParser::ParseBasicHeader(RtpPacket& result, std::span<const uint8_t> buffer)
        {
            using RtcpType = RtcpPacket::RtcpType;

            // The RTP header must be at least 12 bytes long.
            if (buffer.size() < RtpPacket::kRtpBasicHeaderSize)
            {
                return std::unexpected(RtpParsingError(RtpParsingError::ErrorCode::TooShort));
            }

            const uint8_t byte0 = buffer[0];
            const uint8_t byte1 = buffer[1];

            result.header_.version = (byte0 >> 6) & 0x03;
            // RTP version field must equal 2.
            if (result.header_.version != RtpPacket::kRtpVersion) 
            {
                return std::unexpected(RtpParsingError(RtpParsingError::ErrorCode::InvalidVersion));
            }

            // Reject packets that are actually RTCP (SR/RR)
            if (byte1 == static_cast<uint8_t>(RtcpType::Sr) || byte1 == static_cast<uint8_t>(RtcpType::Rr))
            {
                return std::unexpected(RtpParsingError(RtpParsingError::ErrorCode::InvalidPayloadType));
            }

            result.header_.padding = (byte0 >> 5) & 0x01;
            result.header_.extension = (byte0 >> 4) & 0x01;
            result.header_.csrc_count = byte0 & 0x0F;
            result.header_.marker = (byte1 >> 7) & 0x01;
            result.header_.payload_type = byte1 & 0x7F;
            result.header_.sequence_number = Utils::ReadUint16(buffer, 2);
            result.header_.timestamp = Utils::ReadUint32(buffer, 4);
            result.header_.ssrc = Utils::ReadUint32(buffer, 8);

            // Ensure payload type is supported by the codec layer
            if (!AudioTranscoding::IsSupportedPayloadType(result.header_.payload_type))
            {
                return std::unexpected(RtpParsingError(RtpParsingError::ErrorCode::InvalidPayloadType));
            }

            result.metadata_.payload_offset = RtpPacket::kRtpBasicHeaderSize;

            return {};
        }

        std::expected<void, RtpParsingError> RtpParser::ParseCsrcList(RtpPacket& result, std::span<const uint8_t> buffer)
        {
            if (!result.header_.csrc_count) return {};

            size_t csrc_bytes = result.header_.csrc_count * sizeof(uint32_t);
            // Validate the declared CSRC count and ensure sufficient buffer size.
            if (!Utils::EnsureAvailable(buffer, result.metadata_.payload_offset, csrc_bytes) ||
                result.header_.csrc_count > RtpPacket::kMaxCsrcCount)
            {
                return std::unexpected(RtpParsingError(RtpParsingError::ErrorCode::InvalidCSRCList));
            }

            // Read each 32-bit CSRC entry into the header list.
            for (size_t i = 0; i < result.header_.csrc_count; ++i) 
            {
                size_t offset = result.metadata_.payload_offset + i * sizeof(uint32_t);
                uint32_t csrc = Utils::ReadUint32(buffer, offset);
                result.header_.csrc_list[i] = csrc;
            }

            result.metadata_.payload_offset += csrc_bytes;
            result.metadata_.csrc_bytes = csrc_bytes;

            return {};
        }

        std::expected<void, RtpParsingError> RtpParser::ParseExtension(RtpPacket& result, std::span<const uint8_t> buffer)
        {
            if (!result.header_.extension) return {};

            if (!Utils::EnsureAvailable(buffer, result.metadata_.payload_offset, sizeof(uint32_t)))
            {
                return std::unexpected(RtpParsingError(RtpParsingError::ErrorCode::InvalidExtensionHeader));
            }

            // Ensure there are at least 4 bytes for the extension header itself.
            result.extension_header_.profile_defined = Utils::ReadUint16(buffer, result.metadata_.payload_offset);
            result.extension_header_.length_words = Utils::ReadUint16(buffer, result.metadata_.payload_offset + sizeof(uint16_t));
            result.metadata_.payload_offset += RtpPacket::kRtpBasicExtensionHeaderSize;

            size_t extension_data_bytes = result.extension_header_.length_words * sizeof(uint32_t);
            if (!Utils::EnsureAvailable(buffer, result.metadata_.payload_offset, extension_data_bytes))
            {
                return std::unexpected(RtpParsingError(RtpParsingError::ErrorCode::InvalidExtensionHeader));
            }

            // Slice out the extension data segment
            result.extension_header_.extension_data = buffer.subspan(result.metadata_.payload_offset, extension_data_bytes);
            result.metadata_.payload_offset += extension_data_bytes;
            result.metadata_.extension_data_bytes = extension_data_bytes;

            return {};
        }

        std::expected<void, RtpParsingError> RtpParser::ParsePadding(RtpPacket& result, std::span<const uint8_t> buffer)
        {
            if (!result.header_.padding) return {};

            //The last byte of the packet indicates how many bytes of padding were added to the end.
            result.metadata_.padding_bytes = buffer.back();
            // The padding must be less than the payload length.
            if (result.metadata_.padding_bytes == 0 || result.metadata_.padding_bytes > buffer.size() - result.metadata_.payload_offset)
            {
                return std::unexpected(RtpParsingError(RtpParsingError::ErrorCode::InvalidPadding));
            }

            return {};
        }

        std::expected<void, RtpParsingError> RtpParser::ParsePayload(RtpPacket& result, std::span<const uint8_t> buffer)
        {
            if (!Utils::EnsureAvailable(buffer, result.metadata_.payload_offset, result.metadata_.padding_bytes))
            {
                return std::unexpected(RtpParsingError(RtpParsingError::ErrorCode::InvalidPayload));
            }

            const size_t payload_size = buffer.size() - result.metadata_.payload_offset - result.metadata_.padding_bytes;
            result.payload_ = buffer.subspan(result.metadata_.payload_offset, payload_size);

            return {};
        }

        std::ostream& operator<<(std::ostream& os, const RtpPacket& RTP)
        {
            os << "RTP Packet Details:" << '\n' <<
                "Version: " << static_cast<int>(RTP.header_.version) << '\n' <<
                "Padding: " << (RTP.header_.padding ? "True" : "False") << '\n' <<
                "Extension: " << (RTP.header_.extension ? "True" : "False") << '\n' <<
                "Num of csrc: " << static_cast<int>(RTP.header_.csrc_count) << '\n' <<
                "Marker: " << (RTP.header_.marker ? "True" : "False") << '\n' <<
                "Payload Type: " << static_cast<int>(RTP.header_.payload_type) << '\n' <<
                "Sequence Number: " << static_cast<int>(RTP.header_.sequence_number) << '\n' <<
                "Timestamp: " << RTP.header_.timestamp << '\n' <<
                "SSRC: " << RTP.header_.ssrc << '\n';
            if (RTP.header_.extension)
            {
                os << "Extension ID: " << static_cast<int>(RTP.extension_header_.profile_defined) << '\n' <<
                    "Extension Length: " << static_cast<int>(RTP.extension_header_.length_words) << '\n';
            }
            os << "Payload Size: " << RTP.payload_.size() << " bytes\n";
            os << "Number of padding bytes: " << RTP.metadata_.padding_bytes << "\n";

            return os;
        }
    }
}