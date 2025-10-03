#ifndef RTCP_BYE_H
#define RTCP_BYE_H

#include <cstdint>
#include <span>
#include <array>
#include <ostream>
#include "SystemErrors.h"

namespace VTM
{
    namespace PacketParser
    {
        class RtcpBye
        {
        public:
            static constexpr inline size_t kMaxSsrcCount = 31;

        public:
            // === Lifecycle ===
            ~RtcpBye() noexcept = default;

        public:
            // === Accessors ===
            std::span<const uint32_t> Ssrcs() const noexcept { return { ssrcs_.data(), ssrc_count_ }; }

        public:
            // === Operators ===
            friend std::ostream& operator<<(std::ostream& os, const RtcpBye& bye);

        public:
            // === Friend Parser ===
            friend class RtcpByeParser;

        private:
            // === Internal State ===
            RtcpBye() noexcept = default;

        private:
            std::array<uint32_t, kMaxSsrcCount> ssrcs_ = { 0 };
            size_t ssrc_count_ = 0;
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
