#include "RtcpBlockReport.h"

namespace VTM
{
	namespace PacketParser
	{
		std::expected<std::vector<RtcpBlockReport>, RtcpParsingError> RtcpBlockReportParser::Parse(std::span<const uint8_t> blocks_info_view, uint32_t count)
		{
			if (blocks_info_view.size() < static_cast<size_t>(count * RtcpBlockReport::kBlockSize) ||
				count > RtcpBlockReport::kMaxBlockReportListSize)
			{
				return std::unexpected(RtcpParsingError(RtcpParsingError::ErrorCode::InvalidBlockReportSpan));
			}

			std::vector<RtcpBlockReport> blocks;
			blocks.reserve(static_cast<size_t>(count));

			for (uint32_t i = 0; i < count; ++i)
			{
				size_t offset = static_cast<size_t>(i * RtcpBlockReport::kBlockSize);
				auto view = blocks_info_view.subspan(offset, RtcpBlockReport::kBlockSize);
				blocks.push_back(MakeBlockReport(view));
			}

			return blocks;
		}

		RtcpBlockReport RtcpBlockReportParser::MakeBlockReport(std::span<const uint8_t> blocks_info_view)
		{
			RtcpBlockReport report;

			report.ssrc_ = Utils::ReadUint32(blocks_info_view, 0);
			report.fraction_lost_ = blocks_info_view[4];
			report.total_lost_ = Utils::ReadUint24(blocks_info_view, 5);
			report.last_seq_ = Utils::ReadUint32(blocks_info_view, 8);
			report.jitter_ = Utils::ReadUint32(blocks_info_view, 12);
			report.last_sr_time_ = Utils::ReadUint32(blocks_info_view, 16);
			report.delay_since_sr_ = Utils::ReadUint32(blocks_info_view, 20);

			return report;
		}

		std::ostream& operator<<(std::ostream& os, const RtcpBlockReport& report)
		{
			os << "Block Report:\n";
			os << "  SSRC: " << report.ssrc_ << "\n";
			os << "  Fraction Lost: " << static_cast<int>(report.fraction_lost_) << "\n";
			os << "  Total Lost: " << report.total_lost_ << "\n";
			os << "  Last Sequence Number: " << report.last_seq_ << "\n";
			os << "  Jitter: " << report.jitter_ << "\n";
			os << "  Last SR Time: " << report.last_sr_time_ << "\n";
			os << "  Delay Since Last SR: " << report.delay_since_sr_ << "\n";
			return os;
		}
	}
}