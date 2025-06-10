#include "RtcpReceptionReport.h"
#include "Logger.h"

namespace VTM
{
	namespace PacketParser
	{
		ReceptionReport::ReceptionReport(std::span<const uint8_t> type_info, uint32_t count) :RtcpTypeBase()
		{
			parse_data(type_info, count);
		}

		void ReceptionReport::parse_data(std::span<const uint8_t> type_info, uint32_t count)
		{
			parse_reception_report_ssrc(type_info);
			parse_block_reports(type_info, count);
		}

		void ReceptionReport::parse_reception_report_ssrc(std::span<const uint8_t> type_info)
		{
			size_t offset = 0;
			if (type_info.size() < RTCP_RR_ADD_HEADER_SIZE)
			{
				m_flag = false;
				return;
			}
			m_ssrc = (type_info[offset] << 24) | (type_info[offset + 1] << 16) |
				(type_info[offset + 2] << 8) | type_info[offset + 3];
		}

		void ReceptionReport::parse_block_reports(std::span<const uint8_t> type_info, uint32_t count)
		{
			std::span<const uint8_t> blocks_info = type_info.subspan(RTCP_RR_ADD_HEADER_SIZE);

			if (blocks_info.size() != static_cast<size_t>(count * sizeof(BlockReport)))
			{
				m_flag = false;
				return;
			}

			m_blockReports.reserve(static_cast<size_t>(count));
			for (int i = 0; i < count; ++i)
			{
				std::span<const uint8_t> block = blocks_info.subspan(i * sizeof(BlockReport), sizeof(BlockReport));
				BlockReport block_report;
				make_block_report(block_report, block);
				m_blockReports.push_back(std::move(block_report));
			}
		}

		std::ostream& operator<<(std::ostream& os, const ReceptionReport& report)
		{
			if (report.m_flag)
			{
				os << "Reception Report:\n";
				os << "  SSRC: " << report.m_ssrc << "\n";
				os << "  Block Reports (" << report.m_blockReports.size() << "):\n";
				for (size_t i = 0; i < report.m_blockReports.size(); ++i)
				{
					const RtcpTypeBase::BlockReport& br = report.m_blockReports[i];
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
			else
				os << "Not recpetion report packet";
			
			return os;
		}
	}
}