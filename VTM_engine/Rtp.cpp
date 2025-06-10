#include "Rtp.h"
#include "Logger.h"
#include "Rtcp.h"

namespace VTM 
{
    namespace PacketParser
    {
        RtpPacket::RtpPacket(const std::vector<uint8_t>& packet) 
        {
            if (packet.size() < RTP_BASIC_HEADER_SIZE)
            {
                return;
            }

            m_isRtp = true;
            parse_packet(packet);
        }

        void RtpPacket::parse_packet(const std::vector<uint8_t>& packet)
        {
            parse_rtp_header(packet);

            if (!parse_version_and_type(packet) ||
                !parse_csrc_list(packet) ||
                !parse_padding(packet) ||
                !parse_extension(packet) ||
                !parse_payload(packet))
            {
                LOG_ERROR("Failed to parse RTP packet. Marking as invalid.");
                clear();
            }
            else
            {
                LOG_DEBUG("Successfully parsed RTP packet. Sequence: " + std::to_string(m_header.sequencenumber));
            }
        }

        void RtpPacket::parse_rtp_header(const std::vector<uint8_t>& packet)
        {
            m_header.version = (packet[0] >> 6) & 0x03;
            m_header.padding = (packet[0] >> 5) & 0x01;
            m_header.extension = (packet[0] >> 4) & 0x01;
            m_header.csrccount = packet[0] & 0x0F;
            m_header.marker = (packet[1] >> 7) & 0x01;
            m_header.payloadtype = packet[1] & 0x7F;
            m_header.sequencenumber = (packet[2] << 8) | packet[3];
            m_header.timestamp = (packet[4] << 24) | (packet[5] << 16) | (packet[6] << 8) | packet[7];
            m_header.ssrc = (packet[8] << 24) | (packet[9] << 16) | (packet[10] << 8) | packet[11];

            LOG_TRACE("RTP Header Parsed: " +
                std::string("Version=") + std::to_string(m_header.version) +
                " Padding=" + std::to_string(m_header.padding) +
                " Extension=" + std::to_string(m_header.extension) +
                " CSRC Count=" + std::to_string(m_header.csrccount) +
                " Marker=" + std::to_string(m_header.marker) +
                " PayloadType=" + std::to_string(m_header.payloadtype) +
                " SequenceNumber=" + std::to_string(m_header.sequencenumber) +
                " Timestamp=" + std::to_string(m_header.timestamp) +
                " SSRC=" + std::to_string(m_header.ssrc));
        }


        bool RtpPacket::parse_version_and_type(const std::vector<uint8_t>& packet)
        {
            /*RTP version field must equal 2.*/
            if (static_cast<int>(m_header.version) != RTP_VERSION)
            {
                LOG_ERROR("RTP version mismatch. Expected=" + std::to_string(RTP_VERSION) + " Got=" + std::to_string(m_header.version));
                return false;
            }
            /*The payload type must be known, and in particular it must not be equal to SR or RR.*/
            if (static_cast<int>(packet[1]) == RtcpPacket::SR || static_cast<int>(packet[1]) == RtcpPacket::RR)
            {
                LOG_ERROR("RTCP packet detected instead of RTP. Type=" + std::to_string(packet[1]));
                return false;
            }

            m_metadata.payload_offset = RTP_BASIC_HEADER_SIZE;
            return true;
        }

        bool RtpPacket::parse_csrc_list(const std::vector<uint8_t>& packet)
        {
            /*The length of the packet must be consistent with CC*/
            if (m_header.csrccount == 0)
                return true;

            m_metadata.csrc_length = static_cast<size_t>(m_header.csrccount * sizeof(uint32_t));
            if (packet.size() < RTP_BASIC_HEADER_SIZE + m_metadata.csrc_length)
            {
                LOG_ERROR("Packet too short for CSRC list.");
                return false;
            }

            m_header.csrc.assign(packet.begin() + RTP_BASIC_HEADER_SIZE,
                packet.begin() + RTP_BASIC_HEADER_SIZE + m_metadata.csrc_length);
            m_metadata.payload_offset += m_metadata.csrc_length;

            LOG_TRACE("Parsed CSRC list. Count=" + std::to_string(m_header.csrccount));
            return true;
        }

        bool RtpPacket::parse_padding(const std::vector<uint8_t>& packet)
        {
            /*If the P bit is set, then the last octet of the packet must
            contain a valid octet count, in particular, less than the total
            packet length minus the header size.*/
            if (!m_header.padding)
                return true;

            m_metadata.numpadbytes = packet.back();

            if (m_metadata.numpadbytes == 0 || m_metadata.numpadbytes > packet.size() - m_metadata.payload_offset)
            {
                LOG_ERROR("Invalid RTP padding length: " + std::to_string(m_metadata.numpadbytes));
                return false;
            }

            LOG_TRACE("Padding bytes: " + std::to_string(m_metadata.numpadbytes));
            return true;
        }

        bool RtpPacket::parse_extension(const std::vector<uint8_t>& packet)
        {
            /*The X bit must be zero if the profile does not specify that the
            header extension mechanism may be used.  Otherwise, the extension
            length field must be less than the total packet size minus the
            fixed header length and padding.*/
            if (!m_header.extension)
                return true;

            if (packet.size() < m_metadata.payload_offset + RTP_BASIC_EXTENSION_HEADER_SIZE)
            {
                LOG_ERROR("Insufficient packet size for RTP extension header.");
                return false;
            }

            m_extensionHeader.profile_defined = (packet[m_metadata.payload_offset] << 8) | packet[m_metadata.payload_offset + 1];
            m_extensionHeader.length = (packet[m_metadata.payload_offset + 2] << 8) | packet[m_metadata.payload_offset + 3];
            m_metadata.payload_offset += RTP_BASIC_EXTENSION_HEADER_SIZE;

            m_metadata.extension_data_length = m_extensionHeader.length * sizeof(uint32_t);
            if (packet.size() < m_metadata.payload_offset + m_metadata.extension_data_length)
            {
                LOG_ERROR("Insufficient packet size for RTP extension data.");
                return false;
            }

            m_extensionHeader.extension_data.assign(packet.begin() + m_metadata.payload_offset,
                packet.begin() + m_metadata.payload_offset + m_metadata.extension_data_length);
            m_metadata.payload_offset += m_metadata.extension_data_length;

            LOG_TRACE("Parsed RTP extension. Profile=" + std::to_string(m_extensionHeader.profile_defined) +
                " Length=" + std::to_string(m_extensionHeader.length));
            return true;
        }

        bool RtpPacket::parse_payload(const std::vector<uint8_t>& packet)
        {
            LOG_TRACE("Packet size: " + std::to_string(packet.size()) +
                ", Payload offset: " + std::to_string(m_metadata.payload_offset) +
                ", Padding: " + std::to_string(m_metadata.numpadbytes));

            if (packet.size() < m_metadata.payload_offset + m_metadata.numpadbytes)
            {
                LOG_ERROR("Invalid RTP payload bounds.");
                return false;
            }

            m_payload.assign(packet.begin() + m_metadata.payload_offset, packet.end() - m_metadata.numpadbytes);
            LOG_TRACE("Payload parsed. Size: " + std::to_string(m_payload.size()) + " bytes.");
            return true;
        }

        std::optional<std::vector<uint32_t>> RtpPacket::csrc_list() const
        {
            if (m_header.csrccount > 0)
                return m_header.csrc;
            else
                return std::nullopt;
        }

        std::optional<uint16_t> RtpPacket::extension_profile() const
        {
            if (m_header.extension)
                return m_extensionHeader.profile_defined;
            else
                return std::nullopt;
        }

        std::optional<uint16_t> RtpPacket::extension_length() const
        {
            if (m_header.extension)
                return m_extensionHeader.length;
            else
                return std::nullopt;
        }

        std::optional<std::vector<uint8_t>> RtpPacket::extension_data() const
        {
            if (m_header.extension)
                return m_extensionHeader.extension_data;
            else
                return std::nullopt;
        }

        std::ostream& operator<<(std::ostream& os, const RtpPacket& RTP)
        {
            if (RTP.m_isRtp)
            {
                os << "RTP Packet Details:" << '\n' <<
                    "Version: " << static_cast<int>(RTP.m_header.version) << '\n' <<
                    "Padding: " << (RTP.m_header.padding ? "True" : "False") << '\n' <<
                    "Extension: " << (RTP.m_header.extension ? "True" : "False") << '\n' <<
                    "Num of csrc: " << static_cast<int>(RTP.m_header.csrccount) << '\n' <<
                    "Marker: " << (RTP.m_header.marker ? "True" : "False") << '\n' <<
                    "Payload Type: " << static_cast<int>(RTP.m_header.payloadtype) << '\n' <<
                    "Sequence Number: " << static_cast<int>(RTP.m_header.sequencenumber) << '\n' <<
                    "Timestamp: " << RTP.m_header.timestamp << '\n' <<
                    "SSRC: " << RTP.m_header.ssrc << '\n';
                if (RTP.m_header.extension)
                {
                    os << "Extension ID: " << static_cast<int>(RTP.m_extensionHeader.profile_defined) << '\n' <<
                        "Extension Length: " << static_cast<int>(RTP.m_extensionHeader.length) << '\n';
                }
                os << "Payload Size: " << RTP.m_payload.size() << " bytes\n";
                os << "\nNumber of padding bytes: " << RTP.m_metadata.numpadbytes;
            }
            else
            {
                os << "The packet is not a rtp packet\n";
            }
            return os;
        }

        void RtpPacket::clear()
        {
            m_header = {};
            m_extensionHeader = {};
            m_payload.clear();
            m_metadata = {};
            m_isRtp = false;
            LOG_TRACE("RTP packet cleared.");
        }
    }
}



