#ifndef RTCP_PACKET_H
#define RTCP_PACKET_H

#include <variant>
#include "RtcpSenderReport.h"
#include "RtcpReceptionReport.h"
#include "RtcpSdes.h"
#include "RtcpBye.h"
#include "RtcpApp.h"

namespace VTM
{
    namespace PacketParser
    {
        using TypeVariant = std::variant<
            std::monostate,
            RtcpSenderReport,
            RtcpReceptionReport,
            RtcpSourceDescription,
            RtcpBye,
            RtcpApp>;

        class RtcpPacket
        {
        public:
            // === Constants ===
            static constexpr inline uint8_t kRtcpCommonHeaderSize = 4;

        public:
            // === Nested Types ===
            struct RtcpHeader
            {
                uint8_t version : 2;   // RTCP version (should be 2)
                uint8_t padding : 1;   // Padding flag
                uint8_t count : 5;     // Number of items in the report
                uint8_t packet_type;   // Type of RTCP packet (SR, RR, SDES, BYE, APP)
                uint16_t length;       // Packet length in 32-bit words (excluding header)

                RtcpHeader() = default;
                explicit RtcpHeader(std::span<const uint8_t> packet)
                    : version((packet[0] >> 6) & 0x03),
                    padding((packet[0] >> 5) & 0x01),
                    count(packet[0] & 0x1F),
                    packet_type(packet[1]),
                    length(Utils::ReadUint16(packet, 2))
                {
                }
            };

            struct RtcpMetadata
            {
                size_t length_bytes = 0;
                size_t padding_bytes = 0;
            };

            enum class RtcpType
            {
                Sr = 200,
                Rr = 201,
                Sdes = 202,
                Bye = 203,
                App = 204
            };

        public:
            // === Lifecycle ===
            ~RtcpPacket() noexcept = default;

        public:
            // === Accessors ===
            const RtcpHeader& Header() const noexcept { return header_; }
            const TypeVariant& TypeInfo() const noexcept { return type_info_; }
            const RtcpMetadata& Metadata() const noexcept { return metadata_; }

        public:
            // === Operators ===
            friend std::ostream& operator<<(std::ostream& os, const RtcpPacket& pkt);

        public:
            // === Friend Parser ===
            friend class RtcpPacketParser;

        private:
            // === Internal State ===
            RtcpPacket() noexcept = default;
            RtcpHeader header_;
            TypeVariant type_info_ = std::monostate{};
            RtcpMetadata metadata_;
        };

        class RtcpPacketParser
        {
        public:
            // === Public API ===
            static std::expected<RtcpPacket, RtcpParsingError> Parse(std::span<const uint8_t> buffer);

        private:
            // === Internal Helpers ===
            static std::expected<void, RtcpParsingError> ParsePadding(RtcpPacket& result, std::span<const uint8_t> buffer);
            static std::expected<void, RtcpParsingError> ParseType(RtcpPacket& result, std::span<const uint8_t> buffer);
        };
    }
}

#endif // RTCP_PACKET_H
