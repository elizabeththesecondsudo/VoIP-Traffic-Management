#ifndef RTCP_RECEPTION_REPORT_H
#define RTCP_RECEPTION_REPORT_H

#include "RtcpBlockReport.h"

namespace VTM
{
    namespace PacketParser
    {
        class RtcpReceptionReport
        {
        public:
            // === Constants ===
            static constexpr inline size_t kRtcpRrAddHeaderSize = 4;

        public:
            // === Lifecycle ===
            ~RtcpReceptionReport() noexcept = default;

        public:
            // === Accessors ===
            uint32_t Ssrc() const noexcept { return ssrc_; }
            const std::vector<RtcpBlockReport>& BlockReports() const noexcept { return block_reports_; }

        public:
            // === Operators ===
            friend std::ostream& operator<<(std::ostream& os, const RtcpReceptionReport& report);

        public:
            // === Friend Parser ===
            friend class RtcpReceptionReportParser;

        private:
            // === Internal State ===
            RtcpReceptionReport() noexcept = default;
            uint32_t ssrc_ = 0;                            // SSRC of the receiver
            std::vector<RtcpBlockReport> block_reports_;    // Block report data
        };

        class RtcpReceptionReportParser
        {
        public:
            // === API ===
            static std::expected<RtcpReceptionReport, RtcpParsingError> Parse(std::span<const uint8_t> type_info, uint32_t count);
        };
    }
}

#endif // RTCP_RECEPTION_REPORT_H
