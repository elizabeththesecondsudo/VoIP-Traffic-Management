#include "RtcpSenderReport.h"
#include "Logger.h"

namespace VTM
{
	namespace PacketParser
	{
		SenderReport::SenderReport(std::span<const uint8_t> typeInfo, uint32_t count) :RtcpTypeBase()
		{
			parse_data(typeInfo, count);
		}

		void SenderReport::parse_data(std::span<const uint8_t> type_info, uint32_t count)
		{
			parse_sender_report_header(type_info, count);
			parse_block_reports(type_info, count);
		}

		void SenderReport::parse_sender_report_header(std::span<const uint8_t> type_info, uint32_t count)
		{
			size_t offset = 0;

			if (type_info.size() < RTCP_SR_ADD_HEADER_SIZE)
			{
				m_flag = false;
				return;
			}

			m_ssrc = (type_info[offset] << 24) | (type_info[offset + 1] << 16) |
				(type_info[offset + 2] << 8) | type_info[offset + 3];
			offset += 4;

			m_ntpSeconds = (type_info[offset] << 24) | (type_info[offset + 1] << 16) |
				(type_info[offset + 2] << 8) | type_info[offset + 3];
			offset += 4;

			m_ntpFraction = (type_info[offset] << 24) | (type_info[offset + 1] << 16) |
				(type_info[offset + 2] << 8) | type_info[offset + 3];
			offset += 4;

			m_rtpTimestamp = (type_info[offset] << 24) | (type_info[offset + 1] << 16) |
				(type_info[offset + 2] << 8) | type_info[offset + 3];
			offset += 4;

			m_packetsSent = (type_info[offset] << 24) | (type_info[offset + 1] << 16) |
				(type_info[offset + 2] << 8) | type_info[offset + 3];
			offset += 4;

			m_octetsSent = (type_info[offset] << 24) | (type_info[offset + 1] << 16) |
				(type_info[offset + 2] << 8) | type_info[offset + 3];
			offset += 4;
		}

		void SenderReport::parse_block_reports(std::span<const uint8_t> type_info, uint32_t count)
		{
			std::span<const uint8_t> blocks_info = type_info.subspan(RTCP_SR_ADD_HEADER_SIZE);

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

		std::ostream& operator<<(std::ostream& os, const SenderReport& report)
		{
			if (report.m_flag)
			{
				os << "Sender Report:\n";
				os << "  SSRC: " << report.m_ssrc << "\n";
				os << "  NTP Timestamp (Seconds): " << report.m_ntpSeconds << "\n";
				os << "  NTP Timestamp (Fraction): " << report.m_ntpFraction << "\n";
				os << "  RTP Timestamp: " << report.m_rtpTimestamp << "\n";
				os << "  Packets Sent: " << report.m_packetsSent << "\n";
				os << "  Octets Sent: " << report.m_octetsSent << "\n";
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
				os << "Not sender report packet";

			return os;
		}
	}
}