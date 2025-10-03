#include "RtcpSenderReport.h"
#include "Utils.h"

namespace VTM
{
	namespace PacketParser
	{
		std::expected<RtcpSenderReport, RtcpParsingError> RtcpSenderReportParser::Parse(std::span<const uint8_t> type_info, uint32_t count)
		{
			RtcpSenderReport report;
			size_t offset = 0;
			
			if (type_info.size() < RtcpSenderReport::kRtcpSrAddHeaderSize)
			{
				return std::unexpected(RtcpParsingError(RtcpParsingError::ErrorCode::SrHeaderTooShort));
			}

			report.ssrc_ = Utils::ReadUint32(type_info, offset); offset += sizeof(uint32_t);
			report.ntp_seconds_ = Utils::ReadUint32(type_info, offset); offset += sizeof(uint32_t);
			report.ntp_fraction_ = Utils::ReadUint32(type_info, offset); offset += sizeof(uint32_t);
			report.rtp_timestamp_ = Utils::ReadUint32(type_info, offset); offset += sizeof(uint32_t);
			report.packets_sent_ = Utils::ReadUint32(type_info, offset); offset += sizeof(uint32_t);
			report.octets_sent_ = Utils::ReadUint32(type_info, offset); offset += sizeof(uint32_t);

			auto blocks_info_view = type_info.subspan(RtcpSenderReport::kRtcpSrAddHeaderSize);
			auto result = RtcpBlockReportParser::Parse(blocks_info_view, count);
			if (!result)
			{
				return std::unexpected(result.error());
			}
			report.block_reports_ = std::move(*result);

			return report;
		}

		std::ostream& operator<<(std::ostream& os, const RtcpSenderReport& report)
		{
			os << "Sender Report:\n";
			os << "  SSRC: " << report.ssrc_ << "\n";
			os << "  NTP Timestamp (Seconds): " << report.ntp_seconds_ << "\n";
			os << "  NTP Timestamp (Fraction): " << report.ntp_fraction_ << "\n";
			os << "  RTP Timestamp: " << report.rtp_timestamp_ << "\n";
			os << "  Packets Sent: " << report.packets_sent_ << "\n";
			os << "  Octets Sent: " << report.octets_sent_ << "\n";
			os << "  Block Reports (" << report.block_reports_.size() << "):\n";

			for (size_t i = 0; i < report.block_reports_.size(); ++i)
			{
				const auto& br = report.block_reports_[i];
				os << br;
			}

			return os;
		}
	}
}