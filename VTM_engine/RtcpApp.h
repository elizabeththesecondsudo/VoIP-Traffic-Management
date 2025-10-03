#ifndef RTCP_APP_PACKET_H
#define RTCP_APP_PACKET_H

#include <cstdint>
#include <span>
#include <vector>
#include <array>
#include <string>
#include <ostream>
#include "SystemErrors.h"

namespace VTM
{
    namespace PacketParser
    {
        class RtcpApp
        {
        public:
            // === Constants ===
            static constexpr inline uint8_t kRtcpAppAddHeaderSize = 8;
            static constexpr inline size_t kRtcpAppNameSize = 4;

        public:
            // === Lifecycle ===
            ~RtcpApp() noexcept = default;

        public:
            // === Accessors ===
            uint32_t Ssrc() const noexcept { return ssrc_; }
            std::string AppName() const { return std::string(app_name_.begin(), app_name_.end()); }
            std::span<const uint8_t> AppData() const noexcept { return app_data_; }

        public:
            // === Operators ===
            friend std::ostream& operator<<(std::ostream& os, const RtcpApp& app);

        public:
            // === Friend Parser ===
            friend class RtcpAppParser;

        private:
            // === Internal State ===
            RtcpApp() noexcept = default;

        private:
            // === Internal State ===
            uint32_t ssrc_ = 0; // SSRC of the source
            std::array<uint8_t, kRtcpAppNameSize> app_name_ = { 0 }; // 4-character application name (e.g., "TEST")
            std::span<const uint8_t> app_data_; // Application-specific data
        };

        class RtcpAppParser
        {
        public:
            // === API ===
            static std::expected<RtcpApp, RtcpParsingError> Parse(std::span<const uint8_t> type_info);
        };
    }
}

#endif // RTCP_APP_PACKET_H
