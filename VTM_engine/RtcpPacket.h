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
			static constexpr uint8_t kRtcpCommonHeaderSize = 4;

			struct RtcpHeader
			{
				uint8_t version : 2; // RTCP version (should be 2)
				uint8_t padding : 1; // Padding flag
				uint8_t count : 5;   // Number of items in the report
				uint8_t packet_type; // Type of RTCP packet (SR, RR, SDES, BYE, APP)
				uint16_t length; // Length of the RTCP packet in 32-bit words (excluding the header therefore zero is a valid length)

				RtcpHeader() = default;
				RtcpHeader(std::span<const uint8_t> packet)
					:version((packet[0] >> 6) & 0x03),
					padding((packet[0] >> 5) & 0x01),
					count(packet[0] & 0x1F),
					packet_type(packet[1]),
					length(Utils::read_uint16(packet, 2))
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
				SR = 200,
				RR = 201,
				SDES = 202,
				BYE = 203,
				APP = 204
			};

			RtcpPacket(std::span<const uint8_t>);
			~RtcpPacket() noexcept = default;

			uint8_t version() const noexcept { return header_.version; }
			uint8_t padding() const noexcept { return header_.padding; }
			uint8_t count() const noexcept { return header_.count; }
			RtcpType type() const noexcept { return static_cast<RtcpType>(header_.packet_type); }
			uint16_t length_field() const noexcept { return header_.length; }
			size_t number_of_padding_bytes() const noexcept { return metadata_.padding_bytes; }
			size_t packet_length() const noexcept { return metadata_.length_bytes; }
			bool is_packet_rtcp() const noexcept { return is_rtcp_; }
			std::optional<SenderReport> sender_report() const noexcept;
			std::optional<ReceptionReport> reception_report() const noexcept;
			std::optional<SourceDescription> source_description() const noexcept;
			std::optional<Bye> bye() const noexcept;
			std::optional<App> app() const noexcept;

			friend std::ostream& operator<<(std::ostream&, const RtcpPacket&);

		private:
			void parse_packet(std::span<const uint8_t>);
			void parse_rtcp_type_info(std::span<const uint8_t>);
			bool parse_padding(std::span<const uint8_t>);
			void validate_type_parsing();
			void clear() noexcept;

			RtcpHeader header_;
			std::variant<std::monostate, SenderReport, ReceptionReport, SourceDescription, Bye, App> type_info_ = std::monostate{};
			RtcpMetadata metadata_;
			bool is_rtcp_ = true;
		};
	}
}

#endif // !RTCP_PACKET_H
