#include "Rtp.h"
#include "Logger.h"
#include "RtcpCompoundPacket.h"
#include "Utils.h"
#include "Codec.h"

namespace VTM
{
    namespace PacketParser
    {
        RtpPacket::RtpPacket(std::span<const uint8_t> packet)
        {
            parse_packet(packet);
        }

        void RtpPacket::parse_packet(std::span<const uint8_t> packet)
        {
            if (!parse_basic_header(packet) ||
                !parse_csrc_list(packet) ||
                !parse_padding(packet) ||
                !parse_extension(packet) ||
                !parse_payload(packet))
            {
                LOG_ERROR("Failed to parse RTP packet. Marking as invalid.");
                clear();
            }
            else LOG_DEBUG(std::format("Successfully parsed RTP packet. Sequence: {}", header_.sequence_number));
        }

        bool RtpPacket::parse_basic_header(std::span<const uint8_t> packet) noexcept
        {
            using RtcpType = RtcpPacket::RtcpType;

            if (packet.size() < kRtpBasicHeaderSize)
            {
                LOG_ERROR(std::format("Packet too short for RTP, size={}", packet.size()));
                return false;
            }

            const uint8_t byte0 = packet[0];
            const uint8_t byte1 = packet[1];

            header_.version = (byte0 >> 6) & 0x03;
            /*RTP version field must equal 2.*/
            if (header_.version != kRtpVersion)
            {
                LOG_ERROR("Invalid RTP version field value, not equal to 2");
                return false;
            }
            /*The payload type must be known, and in particular it must not be equal to SR or RR.*/
            if (byte1 == static_cast<uint8_t>(RtcpType::SR) || byte1 == static_cast<uint8_t>(RtcpType::RR))
            {
                LOG_ERROR(std::format("Invalid RTCP type received in RTP header, pt={}", static_cast<int>(header_.payload_type)));
                return false;
            }

            header_.padding = (byte0 >> 5) & 0x01;
            header_.extension = (byte0 >> 4) & 0x01;
            header_.csrc_count = byte0 & 0x0F;
            header_.marker = (byte1 >> 7) & 0x01;
            header_.payload_type = byte1 & 0x7F;
            header_.sequence_number = Utils::read_uint16(packet, 2);
            header_.timestamp = Utils::read_uint32(packet, 4);
            header_.ssrc = Utils::read_uint32(packet, 8);

            if (!AudioTranscoding::is_supported_payload_type(header_.payload_type))
            {
                LOG_ERROR(std::format("Unsupported RTP payload type: {}", static_cast<int>(header_.payload_type)));
                return false;
            }

            metadata_.payload_offset = kRtpBasicHeaderSize;

            return true;
        }

        bool RtpPacket::parse_csrc_list(std::span<const uint8_t> packet)
        {
            /*The length of the packet must be consistent with CC*/
            if (!header_.csrc_count)
            {
                return true;
            }

            metadata_.csrc_bytes = static_cast<size_t>(header_.csrc_count * sizeof(uint32_t));
            if (!Utils::ensure_available(packet, kRtpBasicHeaderSize, metadata_.csrc_bytes))
            {
                LOG_ERROR("Packet too short for CSRC list.");
                return false;
            }

            header_.csrc_list.assign(packet.begin() + kRtpBasicHeaderSize, packet.begin() + kRtpBasicHeaderSize + metadata_.csrc_bytes);
            metadata_.payload_offset += metadata_.csrc_bytes;

            return true;
        }

        bool RtpPacket::parse_padding(std::span<const uint8_t> packet)
        {
            /*If the P bit is set, then the last octet of the packet must
            contain a valid octet count, in particular, less than the total
            packet length minus the header size.*/
            if (!header_.padding)
            {
                return true;
            }

            metadata_.padding_bytes = packet.back();

            if (metadata_.padding_bytes == 0 || metadata_.padding_bytes > packet.size() - metadata_.payload_offset)
            {
                LOG_ERROR(std::format("Invalid RTP padding length: {}", metadata_.padding_bytes));
                return false;
            }

            LOG_TRACE(std::format("Padding bytes: {}", metadata_.padding_bytes));
            return true;
        }

        bool RtpPacket::parse_extension(std::span<const uint8_t> packet)
        {
            /*The X bit must be zero if the profile does not specify that the
            header extension mechanism may be used.  Otherwise, the extension
            length field must be less than the total packet size minus the
            fixed header length and padding.*/
            if (!header_.extension)
            {
                return true;
            }

            if (!Utils::ensure_available(packet, metadata_.payload_offset, kRtpBasicExtensionHeaderSize))
            {
                return false;
            }

            const uint16_t profile = Utils::read_uint16(packet, metadata_.payload_offset);
            const uint16_t length = Utils::read_uint16(packet, metadata_.payload_offset + 2);
            metadata_.payload_offset += kRtpBasicExtensionHeaderSize;

            metadata_.extension_data_bytes = length * sizeof(uint32_t);
            if (!Utils::ensure_available(packet, metadata_.payload_offset, metadata_.extension_data_bytes))
            {
                return false;
            }

            extension_header_ = RtpExtensionHeader{
                profile,
                length,
                { packet.begin() + metadata_.payload_offset,
                packet.begin() + metadata_.payload_offset + metadata_.extension_data_bytes }
            };

            metadata_.payload_offset += metadata_.extension_data_bytes;
            return true;
        }

        bool RtpPacket::parse_payload(std::span<const uint8_t> packet)
        {
            LOG_TRACE(std::format("Packet size: {}, Payload offset: {}, Padding: {}", packet.size(), metadata_.payload_offset, metadata_.padding_bytes));

            if (!Utils::ensure_available(packet, metadata_.payload_offset, metadata_.padding_bytes))
            {
                LOG_ERROR("Invalid RTP payload bounds.");
                return false;
            }

            payload_.assign(packet.begin() + metadata_.payload_offset, packet.end() - metadata_.padding_bytes);
            LOG_TRACE(std::format("Payload parsed. Size: {} bytes.", payload_.size()));
            return true;
        }

        std::optional<std::span<const uint32_t>> RtpPacket::csrc_list() const noexcept
        {
            return header_.csrc_count ? std::optional<std::span<const uint32_t>>(header_.csrc_list)
                : std::nullopt;
        }

        std::optional<uint16_t> RtpPacket::extension_profile() const noexcept
        {
            return header_.extension ? std::optional<uint16_t>(extension_header_.profile_defined)
                : std::nullopt;
        }

        std::optional<uint16_t> RtpPacket::extension_length() const noexcept
        {
            return header_.extension ? std::optional<uint16_t>(extension_header_.length_words)
                : std::nullopt;
        }

        std::optional<std::span<const uint8_t>> RtpPacket::extension_data() const noexcept
        {
            return header_.extension ? std::optional<std::span<const uint8_t>>(extension_header_.extension_data)
                : std::nullopt;
        }

        std::ostream& operator<<(std::ostream& os, const RtpPacket& RTP)
        {
            if (RTP.is_rtp_)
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
                os << "\nNumber of padding bytes: " << RTP.metadata_.padding_bytes;
            }
            else os << "The packet is not a rtp packet\n";

            return os;
        }

        void RtpPacket::clear() noexcept
        {
            header_ = {};
            extension_header_ = {};
            payload_.clear();
            metadata_ = {};
            is_rtp_ = false;
        }
    }
}