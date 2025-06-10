#ifndef RTCP_PACKET_H
#define RTCP_PACKET_H
#include <array>
#include <vector>
#include <variant>
#include <iostream>
#include <optional>
#include "RtcpSenderReport.h"
#include "RtcpReceptionReport.h"
#include "RtcpSdes.h"
#include "RtcpBye.h"
#include "RtcpApp.h"

namespace VTM 
{
	namespace PacketParser
	{
		class RtcpPacket
		{
		public:
			static constexpr uint8_t RTCP_COMMON_HEADER_SIZE = 4;

			struct RTCPHeader
			{
				uint8_t version : 2; // RTCP version (should be 2)
				uint8_t padding : 1; // Padding flag
				uint8_t count : 5;   // Number of items in the report
				uint8_t packet_type; // Type of RTCP packet (SR, RR, SDES, BYE, APP)
				uint16_t length; // Length of the RTCP packet in 32-bit words (excluding the header therefore zero is a valid length)
			};

			struct RTCPMetadata
			{
				size_t length_bytes = 0;
				size_t numpadbytes = 0;
			};

			enum RTCPType : uint8_t
			{
				SR = 200,
				RR = 201,
				SDES = 202,
				BYE = 203,
				APP = 204
			};

			RtcpPacket(std::span<const uint8_t>);
			~RtcpPacket() = default;
			uint8_t version() const { return m_header.version; }
			uint8_t padding() const { return m_header.padding; }
			uint8_t count() const { return m_header.count; }
			RTCPType type() const { return static_cast<RTCPType>(m_header.packet_type); }
			uint16_t length_field() const { return m_header.length; }
			size_t padding_bytes_count() const { return m_metadata.numpadbytes; }
			size_t packet_length() const { return m_metadata.length_bytes; }
			bool is_packet_rtcp() const { return m_isRtcp; }
			std::optional<SenderReport> sender_report() const;
			std::optional<ReceptionReport> reception_report() const;
			std::optional<SourceDescription> source_description() const;
			std::optional<Bye> bye() const;
			std::optional<App> app() const;
			friend std::ostream& operator<<(std::ostream&, const RtcpPacket&);

		private:
			void parse_packet(std::span<const uint8_t>);
			void parse_rtcp_common_header(std::span<const uint8_t>);
			void parse_rtcp_type_info(std::span<const uint8_t>);
			bool parse_padding(std::span<const uint8_t>);
			void validate_type_parsing();
			void clear();

			RTCPHeader m_header;
			std::variant<std::monostate, SenderReport, ReceptionReport, SourceDescription, Bye, App> m_rtcpTypeInfo;
			RTCPMetadata m_metadata;
			bool m_isRtcp = true;
		};
	}
}

#endif // !RTCP_PACKET_H
