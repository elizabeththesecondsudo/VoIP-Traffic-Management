#include "RtcpSenderReport.h"
#include "Logger.h"
#include "Utils.h"

namespace VTM
{
	namespace PacketParser
	{
		SenderReport::SenderReport(std::span<const uint8_t> type_info, uint32_t count) 
		{
			parse_data(type_info, count);
		}

		void SenderReport::parse_data(std::span<const uint8_t> type_info, uint32_t count)
		{
			parse_sender_report_header(type_info, count);

			auto blocks_info_view = type_info.subspan(kRtcpSrAddHeaderSize);
			block_reports_ = make_block_reports(blocks_info_view, count);
		}

		void SenderReport::parse_sender_report_header(std::span<const uint8_t> type_info, uint32_t count)
		{
			size_t offset = 0;

			if (type_info.size() < kRtcpSrAddHeaderSize)
			{
				LOG_ERROR("Sender Report header too short. Expected at least " + std::to_string(kRtcpSrAddHeaderSize) + " bytes, got " + std::to_string(type_info.size()) + ".");
				flag_ = false;
				return;
			}

			LOG_DEBUG("Parsing Sender Report header.");
			ssrc_ = Utils::read_uint32(type_info, offset); offset += sizeof(uint32_t);
			ntp_seconds_ = Utils::read_uint32(type_info, offset); offset += sizeof(uint32_t);
			ntp_fraction_ = Utils::read_uint32(type_info, offset); offset += sizeof(uint32_t);
			rtp_timestamp_ = Utils::read_uint32(type_info, offset); offset += sizeof(uint32_t);
			packets_sent_ = Utils::read_uint32(type_info, offset); offset += sizeof(uint32_t);
			octets_sent_ = Utils::read_uint32(type_info, offset); offset += sizeof(uint32_t);
		}

		std::ostream& operator<<(std::ostream& os, const SenderReport& report)
		{
			if (report.flag_)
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
			else os << "Not sender report packet";

			return os;
		}
	}
}