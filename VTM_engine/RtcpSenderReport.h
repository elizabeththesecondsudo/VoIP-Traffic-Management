#ifndef RTCP_SENDER_REPORT_H
#define RTCP_SENDER_REPORT_H

#include "RtcpTypeBase.h"
#include <vector>

namespace VTM
{
	namespace PacketParser
	{
		class SenderReport :public RtcpTypeBase
		{
		public:
			static constexpr uint8_t kRtcpSrAddHeaderSize = 24;

			SenderReport(std::span<const uint8_t> type_info, uint32_t count);
			~SenderReport() noexcept = default;

			uint32_t ssrc() const noexcept { return ssrc_; }
			uint32_t NTP_seconds() const noexcept { return ntp_seconds_; }
			uint32_t NTP_fraction() const noexcept { return ntp_fraction_; }
			uint32_t RTP_timestamp() const noexcept { return rtp_timestamp_; }
			uint32_t packets_sent() const noexcept { return packets_sent_; }
			uint32_t octets_sent() const noexcept { return octets_sent_; }
			const std::vector<BlockReport>& block_reports() const noexcept { return block_reports_; }

			friend std::ostream& operator<<(std::ostream& os, const SenderReport& report);

		private:
			void parse_data(std::span<const uint8_t> type_info, uint32_t count);
			void parse_sender_report_header(std::span<const uint8_t> type_info, uint32_t count);

			uint32_t ssrc_ = 0;           // SSRC of the sender
			uint32_t ntp_seconds_ = 0;        // NTP timestamp (seconds)
			uint32_t ntp_fraction_ = 0;       // NTP timestamp (fraction)
			uint32_t rtp_timestamp_ = 0;         // RTP timestamp
			uint32_t packets_sent_ = 0;   // Total number of packets sent
			uint32_t octets_sent_ = 0;    // Total number of octets sent
			std::vector<BlockReport> block_reports_; // Block report data			
		};
	}
}

#endif // !RTCP_SENDER_REPORT_H
