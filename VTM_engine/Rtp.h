#ifndef RTP_H
#define RTP_H

#include <span>
#include <array>
#include <limits>
#include "SystemErrors.h"

namespace VTM
{
    namespace PacketParser
    {
        class RtpPacket
        {
        public:
            // === RTP constants ===
            static constexpr inline uint8_t kRtpVersion = 2;
            static constexpr inline uint16_t kMaxSequenceNumber = std::numeric_limits<uint16_t>::max();
            static constexpr inline uint32_t kMaxTimestamp = std::numeric_limits<uint32_t>::max();
            static constexpr inline size_t kMaxCsrcCount = 15;
            static constexpr inline size_t kRtpBasicHeaderSize = 12;
            static constexpr inline size_t kRtpBasicExtensionHeaderSize = 4;

        public:
            // === Header structures ===
            struct RtpHeader
            {
                uint8_t version : 2;
                uint8_t padding : 1;
                uint8_t extension : 1;
                uint8_t csrc_count : 4;
                uint8_t marker : 1;
                uint8_t payload_type : 7;
                uint16_t sequence_number;
                uint32_t timestamp;
                uint32_t ssrc;
                std::array<uint32_t, kMaxCsrcCount> csrc_list = { 0 };
            };

            struct RtpExtensionHeader
            {
                uint16_t profile_defined;
                uint16_t length_words;
                std::span<const uint8_t> extension_data;
            };

            struct RtpMetadata
            {
                size_t padding_bytes = 0;
                size_t payload_offset = 0;
                size_t csrc_bytes = 0;
                size_t extension_data_bytes = 0;
                uint32_t duration_ts = 160;
            };

        public:
            // === Lifecycle ===
            ~RtpPacket() noexcept = default;

            // === Accessors ===
            const RtpHeader& Header() const noexcept { return header_; }
            const RtpExtensionHeader& ExtensionHeader() const noexcept { return extension_header_; }
            std::span<const uint8_t> Payload() const noexcept { return payload_; }
            const RtpMetadata& Metadata() const noexcept { return metadata_; }

            // === Output helper ===
            friend std::ostream& operator<<(std::ostream& os, const RtpPacket& rtp);

            // === Friend parser ===
            friend class RtpParser;

        private:
            // === Construction restricted to parser ===
            RtpPacket() noexcept = default;

        private:
            // === Internal logic ===
            RtpHeader header_;
            RtpExtensionHeader extension_header_;
            std::span<const uint8_t> payload_;
            RtpMetadata metadata_;
        };

        class RtpParser
        {
        public:
            static std::expected<RtpPacket, RtpParsingError> Parse(std::span<const uint8_t> buffer);

        private:
            static std::expected<void, RtpParsingError> ParseBasicHeader(RtpPacket& result, std::span<const uint8_t> buffer);
            static std::expected<void, RtpParsingError> ParseCsrcList(RtpPacket& result, std::span<const uint8_t> buffer);
            static std::expected<void, RtpParsingError> ParseExtension(RtpPacket& result, std::span<const uint8_t> buffer);
            static std::expected<void, RtpParsingError> ParsePadding(RtpPacket& result, std::span<const uint8_t> buffer);
            static std::expected<void, RtpParsingError> ParsePayload(RtpPacket& result, std::span<const uint8_t> buffer);
        };
    }
}

#endif // !RTP_H