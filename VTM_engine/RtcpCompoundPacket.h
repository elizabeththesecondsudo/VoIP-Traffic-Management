#ifndef RTCP_COMPOUND_PACKET_H
#define RTCP_COMPOUND_PACKET_H

#include <ostream>
#include "RtcpPacket.h"

namespace VTM
{
    namespace PacketParser
    {
        class RtcpCompoundPacket
        {
        public:
            // === Lifecycle ===
            ~RtcpCompoundPacket() noexcept = default;

        public:
            // === Accessors ===
            const std::vector<RtcpPacket>& CompoundPacket() const noexcept { return rtcp_compound_packet_; }

        public:
            // === Operators ===
            friend std::ostream& operator<<(std::ostream& os, const RtcpCompoundPacket& packet);

        public:
            // === Friend Parser ===
            friend class RtcpCompoundPacketParser;

        private:
            // === Internal State ===
            RtcpCompoundPacket() noexcept = default;
            std::vector<RtcpPacket> rtcp_compound_packet_;  // RTCP packets forming a compound unit
        };

        class RtcpCompoundPacketParser
        {
        public:
            // === Public API ===
            static std::expected<RtcpCompoundPacket, RtcpParsingError> Parse(std::span<const uint8_t> buffer);

        private:
            // === Internal Helpers ===
            static std::expected<void, RtcpParsingError> ValidateFirstRtcpPacket(std::span<const uint8_t> buffer);
            static std::expected<size_t, RtcpParsingError> ValidateCompoundStructure(std::span<const uint8_t> buffer);
            static std::expected<void, RtcpParsingError> ParseCompoundPackets(RtcpCompoundPacket& packet, std::span<const uint8_t> buffer);
        };
    }
}

#endif // RTCP_COMPOUND_PACKET_H
