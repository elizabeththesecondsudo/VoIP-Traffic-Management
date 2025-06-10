#include <optional>
#include "RtcpPacket.h"
#include "Logger.h"
#include <sstream>
#include <iomanip>

namespace VTM
{
	namespace PacketParser
	{
		RtcpPacket::RtcpPacket(std::span<const uint8_t> packet) 
		{
			m_metadata.length_bytes = packet.size();
			parse_packet(packet);
		}

		void RtcpPacket::parse_packet(std::span<const uint8_t> packet)
		{
			parse_rtcp_common_header(packet);

			if(parse_padding(packet))
			{
				parse_rtcp_type_info(packet);
			}
			else
			{
				clear();
			}
		}
		
		void RtcpPacket::parse_rtcp_common_header(std::span<const uint8_t> packet)
		{
			m_header.version = (packet[0] >> 6) & 0x03;
			m_header.padding = (packet[0] >> 5) & 0x01;
			m_header.count = packet[0] & 0x1F;
			m_header.packet_type = packet[1];
			m_header.length = (packet[2] << 8) | packet[3];
		}

		bool RtcpPacket::parse_padding(std::span<const uint8_t> packet)
		{
			if (!m_header.padding)
				return true;

			m_metadata.numpadbytes = packet.back();
			if (m_metadata.numpadbytes > packet.size() || packet.size() - m_metadata.numpadbytes < RTCP_COMMON_HEADER_SIZE)
			{
				return false;
			}

			return true;
		}

		void RtcpPacket::parse_rtcp_type_info(std::span<const uint8_t> packet)
		{
			std::span<const uint8_t> type_info = packet.subspan(RTCP_COMMON_HEADER_SIZE, 
				packet.size() - RTCP_COMMON_HEADER_SIZE - m_metadata.numpadbytes);

			switch (m_header.packet_type)
			{
			case SR: m_rtcpTypeInfo = SenderReport(type_info, m_header.count); break;
			case RR: m_rtcpTypeInfo = ReceptionReport(type_info, m_header.count); break;
			case SDES: m_rtcpTypeInfo = SourceDescription(type_info, m_header.count); break;
			case BYE: m_rtcpTypeInfo = Bye(type_info, m_header.count); break;
			case APP: m_rtcpTypeInfo = App(type_info); break;
			}

			validate_type_parsing();
		}

		void RtcpPacket::validate_type_parsing()
		{
			m_isRtcp = std::visit([](auto&& packet) -> bool
				{
						using P = std::decay_t<decltype(packet)>;
						if constexpr (std::is_same_v<P, std::monostate>)
							return false;
						else
							return packet.flag();
				}, m_rtcpTypeInfo);

			if (!m_isRtcp)
				clear();
		}

		void RtcpPacket::clear()
		{
			m_header = { 0 };
			m_rtcpTypeInfo = std::monostate{};
			m_metadata = { 0 };
			m_isRtcp = false;
		}

		std::optional<SenderReport> RtcpPacket::sender_report() const
		{
			if (std::holds_alternative<SenderReport>(m_rtcpTypeInfo))
				return std::get<SenderReport>(m_rtcpTypeInfo);
			return std::nullopt;
		}
		std::optional<ReceptionReport> RtcpPacket::reception_report() const
		{
			if (std::holds_alternative<ReceptionReport>(m_rtcpTypeInfo))
				return std::get<ReceptionReport>(m_rtcpTypeInfo);
			return std::nullopt;
		}
		std::optional<SourceDescription> RtcpPacket::source_description() const
		{
			if (std::holds_alternative<SourceDescription>(m_rtcpTypeInfo))
				return std::get<SourceDescription>(m_rtcpTypeInfo);
			return std::nullopt;
		}
		std::optional<Bye> RtcpPacket::bye() const
		{
			if (std::holds_alternative<Bye>(m_rtcpTypeInfo))
				return std::get<Bye>(m_rtcpTypeInfo);
			return std::nullopt;
		}
		std::optional<App> RtcpPacket::app() const
		{
			if (std::holds_alternative<App>(m_rtcpTypeInfo))
				return std::get<App>(m_rtcpTypeInfo);
			return std::nullopt;
		}

		std::ostream& operator<<(std::ostream& os, const RtcpPacket& pkt)
		{
			if (pkt.m_isRtcp)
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
					}, pkt.m_rtcpTypeInfo);
			}
			else
				os << "Packet is RTCP packet";

			return os;
		}
	}
}