#include "RtcpReceptionReport.h"

namespace VTM
{
	namespace PacketParser
	{
		std::expected<RtcpReceptionReport, RtcpParsingError> RtcpReceptionReportParser::Parse(std::span<const uint8_t> type_info, uint32_t count)
		{
			RtcpReceptionReport report;

			if (type_info.size() < RtcpReceptionReport::kRtcpRrAddHeaderSize)
			{
				return std::unexpected(RtcpParsingError(RtcpParsingError::ErrorCode::RrHeaderTooShort));
			}

			report.ssrc_ = Utils::ReadUint32(type_info, 0);

			auto blocks_info_view = type_info.subspan(RtcpReceptionReport::kRtcpRrAddHeaderSize);
			auto result = RtcpBlockReportParser::Parse(blocks_info_view, count);
			if (!result)
			{
				return std::unexpected(result.error());
			}
			report.block_reports_ = std::move(*result);

			return report;
		}

		std::ostream& operator<<(std::ostream& os, const RtcpReceptionReport& report)
		{
			os << "Reception Report:\n";
			os << "  SSRC: " << report.ssrc_ << "\n";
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