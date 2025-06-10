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
			static constexpr uint8_t RTCP_SR_ADD_HEADER_SIZE = 24;

			SenderReport(std::span<const uint8_t>, uint32_t);
			~SenderReport() = default;
			uint32_t ssrc() const { return m_ssrc; }
			uint32_t NTP_seconds() const { return m_ntpSeconds; }
			uint32_t NTP_fraction() const { return m_ntpFraction; }
			uint32_t RTP_timestamp() const { return m_rtpTimestamp; }
			uint32_t packets_sent() const { return m_packetsSent; }
			uint32_t octets_sent() const { return m_octetsSent; }
			const std::vector<BlockReport>& block_reports() const { return m_blockReports; }
			friend std::ostream& operator<<(std::ostream&, const SenderReport&);

		private:
			void parse_data(std::span<const uint8_t>, uint32_t);
			void parse_sender_report_header(std::span<const uint8_t>, uint32_t);
			void parse_block_reports(std::span<const uint8_t>, uint32_t);

			uint32_t m_ssrc = 0;           // SSRC of the sender
			uint32_t m_ntpSeconds = 0;        // NTP timestamp (seconds)
			uint32_t m_ntpFraction = 0;       // NTP timestamp (fraction)
			uint32_t m_rtpTimestamp = 0;         // RTP timestamp
			uint32_t m_packetsSent = 0;   // Total number of packets sent
			uint32_t m_octetsSent = 0;    // Total number of octets sent
			std::vector<BlockReport> m_blockReports; // Block report data			
		};
	}
}

#endif // !RTCP_SENDER_REPORT_H
