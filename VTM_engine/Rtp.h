#ifndef RTP_H
#define RTP_H

#include <iostream>
#include <vector>
#include <string_view>
#include <optional>
#include <span>
#include "Utils.h"
#include <limits>

namespace VTM
{
    namespace PacketParser
    {
        class RtpPacket
        {
        public:
            static constexpr uint8_t kRtpVersion= 2; 
            static constexpr uint16_t kMaxSequenceNumber = std::numeric_limits<uint16_t>::max();
            static constexpr uint32_t kMaxTimestamp = std::numeric_limits<uint32_t>::max();
            static constexpr uint8_t kRtpBasicHeaderSize = 12;
            static constexpr uint8_t kRtpBasicExtensionHeaderSize = 4;

            struct RtpHeader
            {
                uint8_t version : 2; //typically set to 2 for the current RTP version
                uint8_t padding : 1; //1 if padding bytes are present at the end of the packet, 0 otherwise
                uint8_t extension : 1; //1 if an extension header is present, 0 otherwise
                uint8_t csrc_count : 4; //specifies how many CSRCs are included in the header
                uint8_t marker : 1; //used to indicate significant events in the stream
                uint8_t payload_type : 7; //indicates the format of the media payload
                uint16_t sequence_number; //increments with each packet, used to detect packet loss and out of order pacckets
                uint32_t timestamp; //indicates the sampling instant of the first payload byte
                uint32_t ssrc; //uniquely identifies the source of the RTP stream
                std::vector<uint32_t> csrc_list; //identifies contributing sources for a mixed media stream
            };
            struct RtpExtensionHeader
            {
                uint16_t profile_defined; //defines the format of the extension data
                uint16_t length_words; //in 32-bit words (excluding this field and the profile - therefore zero is a valid length)
                std::vector<uint8_t> extension_data; // Application-specific extension data.
            };
            struct RtpMetadata
            {
                size_t padding_bytes = 0; //Number of padding bytes at the end of the packet (if padding is enabled)
                size_t payload_offset = 0; //Offset from the start of the packet to the beginning of the payload
                size_t csrc_bytes = 0;
                size_t extension_data_bytes = 0;
                uint32_t duration_ts = 160;
            };

            RtpPacket(std::span<const uint8_t> packet);
            ~RtpPacket() noexcept = default;

            uint8_t version() const noexcept { return header_.version; }
            uint8_t padding() const noexcept { return header_.padding; }
            uint8_t extension() const noexcept { return header_.extension; }
            uint8_t csrc_count() const noexcept { return header_.csrc_count; }
            uint8_t marker() const noexcept { return header_.marker; }
            uint8_t payload_type() const noexcept { return header_.payload_type; }
            uint16_t sequence_number() const noexcept { return header_.sequence_number; }
            uint32_t timestamp() const noexcept { return header_.timestamp; }
            uint32_t ssrc() const noexcept { return header_.ssrc; }
            size_t number_of_padding_bytes() const noexcept { return metadata_.padding_bytes; }
            size_t payload_offset() const noexcept { return metadata_.payload_offset; }
            bool is_packet_rtp() const noexcept { return is_rtp_; }
            uint32_t duration() const noexcept { return metadata_.duration_ts; }
            std::optional<std::span<const uint32_t>> csrc_list() const noexcept;
            std::optional<uint16_t> extension_profile() const noexcept;
            std::optional<uint16_t> extension_length() const noexcept;
            std::optional<std::span<const uint8_t>> extension_data() const noexcept;
            const std::vector<uint8_t>& payload() const noexcept { return payload_; }

            friend std::ostream& operator<<(std::ostream& os, const RtpPacket& RTP);

        private:
            void clear() noexcept;
            void parse_packet(std::span<const uint8_t> packet);
            bool parse_basic_header(std::span<const uint8_t> packet) noexcept;
            bool parse_csrc_list(std::span<const uint8_t> packet);
            bool parse_padding(std::span<const uint8_t> packet);
            bool parse_extension(std::span<const uint8_t> packet);
            bool parse_payload(std::span<const uint8_t> packet);

            RtpHeader header_;
            RtpExtensionHeader extension_header_;
            std::vector<uint8_t> payload_; //contains the actual media
            RtpMetadata metadata_;
            bool is_rtp_ = true; //Flag to indicate if this represents a valid RTP packet
        };
    }
}

#endif // !RTP_H