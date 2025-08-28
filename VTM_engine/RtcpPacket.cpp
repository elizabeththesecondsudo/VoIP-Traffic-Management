#include "RtcpPacket.h"
#include "Logger.h"

namespace VTM
{
	namespace PacketParser
	{
		RtcpPacket::RtcpPacket(std::span<const uint8_t> packet) 
		{
			metadata_.length_bytes = packet.size();
			parse_packet(packet);
		}

		void RtcpPacket::parse_packet(std::span<const uint8_t> packet)
		{
			header_ = RtcpHeader(packet);

			if (parse_padding(packet)) 
			{
				LOG_DEBUG("Padding check passed. Proceeding to parse RTCP type info.");
				parse_rtcp_type_info(packet);
			}
			else
			{
				LOG_ERROR("Invalid padding detected. Clearing packet.");
				clear();
			}
		}

		bool RtcpPacket::parse_padding(std::span<const uint8_t> packet)
		{
			if (!header_.padding) return true;

			metadata_.padding_bytes = packet.back();

			if (metadata_.padding_bytes > packet.size()) 
			{
				LOG_ERROR("Padding byte value exceeds packet size. Padding: " + std::to_string(metadata_.padding_bytes) + ", Packet size: " + std::to_string(packet.size()));
				return false;
			}

			if (packet.size() - metadata_.padding_bytes < kRtcpCommonHeaderSize)
			{
				LOG_ERROR("Packet too small after removing padding. Remaining: " + std::to_string(packet.size() - metadata_.padding_bytes) + ", Required: " + std::to_string(kRtcpCommonHeaderSize));
				return false;
			}

			return true;
		}

		void RtcpPacket::parse_rtcp_type_info(std::span<const uint8_t> packet)
		{
			auto type_info = packet.subspan(kRtcpCommonHeaderSize, packet.size() - kRtcpCommonHeaderSize - metadata_.padding_bytes);
			const auto packet_type = static_cast<RtcpType>(header_.packet_type);

			switch (packet_type)
			{
			case RtcpType::SR:
				LOG_DEBUG("Parsing Sender Report (SR)."); 
				type_info_ = SenderReport(type_info, header_.count);
				break;
			case RtcpType::RR:
				LOG_DEBUG("Parsing Reception Report (RR).");
				type_info_ = ReceptionReport(type_info, header_.count);
				break;
			case RtcpType::SDES:
				LOG_DEBUG("Parsing Source Description (SDES).");
				type_info_ = SourceDescription(type_info, header_.count);
				break;
			case RtcpType::BYE:
				LOG_DEBUG("Parsing BYE packet.");
				type_info_ = Bye(type_info, header_.count);
				break;
			case RtcpType::APP:
				LOG_DEBUG("Parsing APP packet.");
				type_info_ = App(type_info);
				break;
			default:
				LOG_WARNING("Unknown RTCP packet type: " + std::to_string(header_.packet_type));
				type_info_ = std::monostate{};
				break;
			}

			validate_type_parsing();
		}

		void RtcpPacket::validate_type_parsing()
		{
			is_rtcp_ = std::visit([](auto&& packet) -> bool
			{
				using P = std::decay_t<decltype(packet)>;
				if constexpr (std::is_same_v<P, std::monostate>) return false;
				else return packet.flag();
			}, type_info_);

			if (!is_rtcp_) 
			{
				LOG_ERROR("RTCP type validation failed. Packet is invalid.");
				clear();
			}
			else LOG_DEBUG("RTCP packet successfully parsed and validated.");
		}

		void RtcpPacket::clear() noexcept
		{
			header_ = { };
			type_info_ = std::monostate{};
			metadata_ = { };
			is_rtcp_ = false;
		}

		std::optional<SenderReport> RtcpPacket::sender_report() const noexcept
		{
			if (std::holds_alternative<SenderReport>(type_info_)) return std::get<SenderReport>(type_info_);
			return std::nullopt;
		}
		std::optional<ReceptionReport> RtcpPacket::reception_report() const noexcept
		{
			if (std::holds_alternative<ReceptionReport>(type_info_)) return std::get<ReceptionReport>(type_info_);
			return std::nullopt;
		}
		std::optional<SourceDescription> RtcpPacket::source_description() const noexcept
		{
			if (std::holds_alternative<SourceDescription>(type_info_)) return std::get<SourceDescription>(type_info_);
			return std::nullopt;
		}
		std::optional<Bye> RtcpPacket::bye() const noexcept
		{
			if (std::holds_alternative<Bye>(type_info_)) return std::get<Bye>(type_info_);
			return std::nullopt;
		}
		std::optional<App> RtcpPacket::app() const noexcept
		{
			if (std::holds_alternative<App>(type_info_)) return std::get<App>(type_info_);
			return std::nullopt;
		}

		std::ostream& operator<<(std::ostream& os, const RtcpPacket& pkt)
		{
			if (pkt.is_rtcp_)
			{
				os << "RTCP Packet Information:" << std::endl;
				os << "Version: " << static_cast<int>(pkt.version()) << std::endl;
				os << "Padding: " << static_cast<int>(pkt.padding()) << std::endl;
				os << "Count: " << static_cast<int>(pkt.count()) << std::endl;
				os << "Packet Type: " << static_cast<int>(pkt.type()) << std::endl;
				os << "Length: " << pkt.packet_length() << std::endl;

				std::visit([&os](auto&& pkt_type) {
					using T = std::decay_t<decltype(pkt_type)>;
					if constexpr (std::is_same_v<T, SenderReport>)
					{
						os << "Sender Report: " << std::endl;
						os << pkt_type;
					}
					else if constexpr (std::is_same_v<T, ReceptionReport>)
					{
						os << "Reception Report: " << std::endl;
						os << pkt_type;
					}
					else if constexpr (std::is_same_v<T, SourceDescription>)
					{
						os << "Source Description: " << std::endl;
						os << pkt_type;
					}
					else if constexpr (std::is_same_v<T, Bye>)
					{
						os << "Bye: " << std::endl;
						os << pkt_type;
					}
					else if constexpr (std::is_same_v<T, App>)
					{
						os << "App: " << std::endl;
						os << pkt_type;
					}
					}, pkt.type_info_);
			}
			else os << "Packet is RTCP packet";

			return os;
		}
	}
}