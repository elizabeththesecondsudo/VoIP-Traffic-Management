#ifndef RTCP_BYE_H
#define RTCP_BYE_H

#include <cstdint>
#include <span>
#include <vector>
#include <ostream>
#include "SystemErrors.h"

namespace VTM
{
    namespace PacketParser
    {
        class RtcpBye
        {
        public:
            // === Lifecycle ===
            ~RtcpBye() noexcept = default;

        public:
            // === Accessors ===
            const std::vector<uint32_t>& Ssrcs() const noexcept { return ssrcs_; }

        public:
            // === Operators ===
            friend std::ostream& operator<<(std::ostream& os, const RtcpBye& bye);

        public:
            // === Friend Parser ===
            friend class RtcpByeParser;

        private:
            // === Internal State ===
            RtcpBye() noexcept = default;
            std::vector<uint32_t> ssrcs_; // SSRCs of sources leaving
        };

        class RtcpByeParser
        {
        public:
            // === Public API ===
            static std::expected<RtcpBye, RtcpParsingError> Parse(std::span<const uint8_t> type_info, uint32_t count);
        };
    }
}

#endif // RTCP_BYE_H
