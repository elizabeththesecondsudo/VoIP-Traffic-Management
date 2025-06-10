#ifndef RTP_H
#define RTP_H
#include <iostream>
#include <vector>
#include <string_view>
#include <optional>

namespace VTM
{
    namespace PacketParser
    {
        class RtpPacket
        {
        public:
            static constexpr uint8_t RTP_VERSION = 2; 
            static constexpr uint16_t MAX_SEQUENCE_NUMBER = UINT16_MAX; 
            static constexpr uint32_t MAX_TIMESTAMP = UINT32_MAX; 
            static constexpr uint8_t RTP_BASIC_HEADER_SIZE = 12; 
            static constexpr uint8_t RTP_BASIC_EXTENSION_HEADER_SIZE = 4; 

            struct RTPHeader
            {
                uint8_t version : 2; //typically set to 2 for the current RTP version
                uint8_t padding : 1; //1 if padding bytes are present at the end of the packet, 0 otherwise
                uint8_t extension : 1; //1 if an extension header is present, 0 otherwise
                uint8_t csrccount : 4; //specifies how many CSRCs are included in the header
                uint8_t marker : 1; //used to indicate significant events in the stream
                uint8_t payloadtype : 7; //indicates the format of the media payload
                uint16_t sequencenumber; //increments with each packet, used to detect packet loss and out of order pacckets
                uint32_t timestamp; //indicates the sampling instant of the first payload byte
                uint32_t ssrc; //uniquely identifies the source of the RTP stream
                std::vector<uint32_t> csrc; //identifies contributing sources for a mixed media stream
            };
            struct RTPExtensionHeader
            {
                uint16_t profile_defined; //defines the format of the extension data
                uint16_t length; //in 32-bit words (excluding this field and the profile - therefore zero is a valid length)
                std::vector<uint8_t> extension_data; // Application-specific extension data.
            };
            struct RTPMetadata
            {
                size_t numpadbytes = 0; //Number of padding bytes at the end of the packet (if padding is enabled)
                size_t payload_offset = 0; //Offset from the start of the packet to the beginning of the payload
                size_t csrc_length = 0;
                size_t extension_data_length = 0;
                uint32_t duration_rtp_units = 512;
            };

            RtpPacket(const std::vector<uint8_t>&);
            ~RtpPacket() = default;

            const std::vector<uint8_t>& payload() const { return m_payload; }
            size_t payload_size() const { return m_payload.size(); }
            uint8_t version() const { return m_header.version; }
            uint8_t padding() const { return m_header.padding; }
            uint8_t extension() const { return m_header.extension; }
            uint8_t csrc_count() const { return m_header.csrccount; }
            uint8_t marker() const { return m_header.marker; }
            uint8_t payload_type() const { return m_header.payloadtype; }
            uint16_t sequence_number() const { return m_header.sequencenumber; }
            uint32_t timestamp() const { return m_header.timestamp; }
            uint32_t ssrc() const { return m_header.ssrc; }
            size_t number_of_padding_bytes() const { return m_metadata.numpadbytes; }
            size_t payload_offset() const { return m_metadata.payload_offset; }
            bool is_packet_rtp() const { return m_isRtp; }
            size_t duration() const { return m_metadata.duration_rtp_units; }
            std::optional<std::vector<uint32_t>> csrc_list() const;
            std::optional<uint16_t> extension_profile() const;
            std::optional<uint16_t> extension_length() const;
            std::optional<std::vector<uint8_t>> extension_data() const;
            friend std::ostream& operator<<(std::ostream&, const RtpPacket&);

        private:
            void clear();
            void parse_rtp_header(const std::vector<uint8_t>&);
            void parse_packet(const std::vector<uint8_t>&);
            bool parse_version_and_type(const std::vector<uint8_t>&);
            bool parse_csrc_list(const std::vector<uint8_t>&);
            bool parse_padding(const std::vector<uint8_t>&);
            bool parse_extension(const std::vector<uint8_t>&);
            bool parse_payload(const std::vector<uint8_t>&);

            RTPHeader m_header;
            RTPExtensionHeader m_extensionHeader;
            std::vector<uint8_t> m_payload; //contains the actual media
            RTPMetadata m_metadata;
            bool m_isRtp = false; //Flag to indicate if this represents a valid RTP packet
        };
    }
}

#endif // !RTP_H
