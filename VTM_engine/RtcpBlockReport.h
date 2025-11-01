#ifndef RTCP_BLOCK_REPORT_H
#define RTCP_BLOCK_REPORT_H

#include <cstdint>
#include <span>
#include <ostream>
#include "Utils.h"
#include "SystemErrors.h"

namespace VTM
{
    namespace PacketParser
    {
        class RtcpBlockReport
        {
        public:
            // === Constants ===
            static constexpr inline size_t kMaxBlockReportListSize = 31;
            static constexpr inline size_t kBlockSize = 24;

        public:
            // === Lifecycle ===
            ~RtcpBlockReport() noexcept = default;

        public:
            // === Accessors ===
            uint32_t Ssrc() const noexcept { return ssrc_; }
            uint8_t FractionLost() const noexcept { return fraction_lost_; }
            uint32_t TotalLost() const noexcept { return total_lost_; }
            uint32_t LastSeq() const noexcept { return last_seq_; }
            uint32_t Jitter() const noexcept { return jitter_; }
            uint32_t LastSrTime() const noexcept { return last_sr_time_; }
            uint32_t DelaySinceSr() const noexcept { return delay_since_sr_; }

        public:
            // === Operators ===
            friend std::ostream& operator<<(std::ostream& os, const RtcpBlockReport& report);

        public:
            // === Friend Classes ===
            friend class RtcpBlockReportParser;
            friend class RtcpSenderReport;

        private:
            // === Lifecycle ===
            RtcpBlockReport() noexcept = default;

        private:
            // === Internal State ===
            uint32_t ssrc_ = 0;             // SSRC of the source being reported
            uint8_t fraction_lost_ = 0;     // Fraction of packets lost
            uint32_t total_lost_ : 24 = 0;  // Total number of packets lost
            uint32_t last_seq_ = 0;         // Extended last sequence number received
            uint32_t jitter_ = 0;           // Interarrival jitter
            uint32_t last_sr_time_ = 0;     // Last SR time
            uint32_t delay_since_sr_ = 0;   // Delay since last SR packet
        };

        class RtcpBlockReportParser
        {
        public:
            // === Public API ===
            static std::expected<std::vector<RtcpBlockReport>, RtcpParsingError> Parse(std::span<const uint8_t> blocks_info_view, uint32_t count);

        private:
            // === Internal Helpers ===
            static RtcpBlockReport MakeBlockReport(std::span<const uint8_t> blocks_info_view);
        };
    }
}

#endif // RTCP_BLOCK_REPORT_H