#include "RtcpPacket.h"
#include "Utils.h"

namespace VTM
{
	namespace PacketParser
	{
		std::expected<RtcpPacket, RtcpParsingError> RtcpPacketParser::Parse(std::span<const uint8_t> buffer)
		{
			RtcpPacket packet;

			if (buffer.size() < RtcpPacket::kRtcpCommonHeaderSize)
			{
				return std::unexpected(RtcpParsingError(RtcpParsingError::ErrorCode::TooSmallForHeader));
			}

			packet.metadata_.length_bytes = buffer.size();
			packet.header_ = RtcpPacket::RtcpHeader(buffer);

			return ParsePadding(packet, buffer)
				.and_then([&]() { return ParseType(packet, buffer); })
				.transform([&]() { return packet; });
		}


		std::expected<void, RtcpParsingError> RtcpPacketParser::ParsePadding(RtcpPacket& result, std::span<const uint8_t> buffer)
		{
			if (!result.header_.padding) return {};

			result.metadata_.padding_bytes = buffer.back();
			if (result.metadata_.padding_bytes > buffer.size())
			{
				return std::unexpected(RtcpParsingError(RtcpParsingError::ErrorCode::InvalidPaddingValue));
			}

			if (!Utils::EnsureAvailable(buffer, result.metadata_.padding_bytes, RtcpPacket::kRtcpCommonHeaderSize))
			{
				return std::unexpected(RtcpParsingError(RtcpParsingError::ErrorCode::InvalidPaddingValue));
			}

			return {};
		}

		std::expected<void, RtcpParsingError> RtcpPacketParser::ParseType(RtcpPacket& result, std::span<const uint8_t> buffer)
		{
			auto type_info = buffer.subspan(RtcpPacket::kRtcpCommonHeaderSize,
				buffer.size() - RtcpPacket::kRtcpCommonHeaderSize - result.metadata_.padding_bytes);

			switch (static_cast<RtcpPacket::RtcpType>(result.header_.packet_type))
			{
			case RtcpPacket::RtcpType::Sr:
				if (auto sr = RtcpSenderReportParser::Parse(type_info, result.header_.count); sr.has_value()) result.type_info_ = std::move(*sr);
				else return std::unexpected(sr.error());
				break;
			case RtcpPacket::RtcpType::Rr:
				if (auto rr = RtcpReceptionReportParser::Parse(type_info, result.header_.count); rr.has_value()) result.type_info_ = std::move(*rr);
				else return std::unexpected(rr.error());
				break;
			case RtcpPacket::RtcpType::Sdes:
				if (auto sdes = RtcpSdesParser::Parse(type_info, result.header_.count); sdes.has_value()) result.type_info_ = std::move(*sdes);
				else return std::unexpected(sdes.error());
				break;
			case RtcpPacket::RtcpType::Bye:
				if (auto bye = RtcpByeParser::Parse(type_info, result.header_.count); bye.has_value()) result.type_info_ = std::move(*bye);
				else return std::unexpected(bye.error());
				break;
			case RtcpPacket::RtcpType::App:
				if (auto app = RtcpAppParser::Parse(type_info); app.has_value()) result.type_info_ = std::move(*app);
				else return std::unexpected(app.error());
				break;
			default: return std::unexpected(RtcpParsingError(RtcpParsingError::ErrorCode::InvalidPacketType));
			}

			return {};
		}

		std::ostream& operator<<(std::ostream& os, const RtcpPacket& packet)
		{
			os << "RTCP Packet Information:" << std::endl;
			os << "Version: " << static_cast<int>(packet.Header().version) << std::endl;
			os << "Padding: " << static_cast<int>(packet.Header().padding) << std::endl;
			os << "Count: " << static_cast<int>(packet.Header().count) << std::endl;
			os << "Packet Type: " << static_cast<int>(packet.Header().packet_type) << std::endl;
			os << "Length words: " << packet.Header().length << std::endl;

			std::visit([&os](auto&& packet_type)
			{
				using T = std::decay_t<decltype(packet_type)>;
				if constexpr (!std::is_same_v<T, std::monostate>)
				{
					os << packet_type;
				}
			}, packet.type_info_);

			return os;
		}
	}
}