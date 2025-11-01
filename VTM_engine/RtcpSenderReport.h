#ifndef RTCP_SENDER_REPORT_H
#define RTCP_SENDER_REPORT_H

#include "RtcpBlockReport.h"

namespace VTM
{
    namespace PacketParser
    {
        class RtcpSenderReport
        {
        public:
            // === Constants ===
            static constexpr inline size_t kRtcpSrAddHeaderSize = 24;

        public:
            // === Lifecycle ===
            ~RtcpSenderReport() noexcept = default;

        public:
            // === Accessors ===
            uint32_t Ssrc() const noexcept { return ssrc_; }
            uint32_t NtpSeconds() const noexcept { return ntp_seconds_; }
            uint32_t NtpFraction() const noexcept { return ntp_fraction_; }
            uint32_t RtpTimestamp() const noexcept { return rtp_timestamp_; }
            uint32_t PacketsSent() const noexcept { return packets_sent_; }
            uint32_t OctetsSent() const noexcept { return octets_sent_; }
            const std::vector<RtcpBlockReport>& BlockReports() const noexcept { return block_reports_; }

        public:
            // === Operators ===
            friend std::ostream& operator<<(std::ostream& os, const RtcpSenderReport& report);

        public:
            // === Friend Parser ===
            friend class RtcpSenderReportParser;

        private:
            // === Lifecycle ===
            RtcpSenderReport() noexcept = default;

        private:
            // === Internal State ===
            uint32_t ssrc_ = 0;
            uint32_t ntp_seconds_ = 0;
            uint32_t ntp_fraction_ = 0;
            uint32_t rtp_timestamp_ = 0;
            uint32_t packets_sent_ = 0;
            uint32_t octets_sent_ = 0;
            std::vector<RtcpBlockReport> block_reports_;
        };

        class RtcpSenderReportParser
        {
        public:
            // === Public API ===
            static std::expected<RtcpSenderReport, RtcpParsingError> Parse(std::span<const uint8_t> type_info, uint32_t count);
        };
    }
}

#endif // RTCP_SENDER_REPORT_H
