#include "RtcpReceptionReport.h"
#include "Logger.h"
#include "Utils.h"

namespace VTM
{
	namespace PacketParser
	{
		ReceptionReport::ReceptionReport(std::span<const uint8_t> type_info, uint32_t count) 
		{
			parse_data(type_info, count);
		}

		void ReceptionReport::parse_data(std::span<const uint8_t> type_info, uint32_t count)
		{
			parse_reception_report_ssrc(type_info);
			
			auto blocks_info_view = type_info.subspan(kRtcpRrAddHeaderSize);
			block_reports_ = make_block_reports(blocks_info_view, count);
		}

		void ReceptionReport::parse_reception_report_ssrc(std::span<const uint8_t> type_info)
		{
			if (type_info.size() < kRtcpRrAddHeaderSize)
			{
				LOG_ERROR("Reception Report header too short. Expected at least " + std::to_string(kRtcpRrAddHeaderSize) + " bytes, got " + std::to_string(type_info.size()) + ".");
				flag_ = false;
				return;
			}

			ssrc_ = Utils::read_uint32(type_info, 0);
			LOG_DEBUG("Parsed Reception Report SSRC: " + std::to_string(ssrc_));
		}

		std::ostream& operator<<(std::ostream& os, const ReceptionReport& report)
		{
			if (report.flag_)
			{
				os << "Reception Report:\n";
				os << "  SSRC: " << report.ssrc_ << "\n";
				os << "  Block Reports (" << report.block_reports_.size() << "):\n";
				for (size_t i = 0; i < report.block_reports_.size(); ++i)
				{
					const auto& br = report.block_reports_[i];
					os << "    Block Report " << i + 1 << ":\n";
					os << "  SSRC: " << br.ssrc << "\n";
					os << "  Fraction Lost: " << static_cast<int>(br.fraction_lost) << "\n";
					os << "  Total Lost: " << br.total_lost << "\n";
					os << "  Last Sequence Number: " << br.last_seq << "\n";
					os << "  Jitter: " << br.jitter << "\n";
					os << "  Last SR Time: " << br.last_SR_time << "\n";
					os << "  Delay Since Last SR: " << br.delay_since_SR << "\n";
				}
			}
			else os << "Not recpetion report packet";
			
			return os;
		}
	}
}