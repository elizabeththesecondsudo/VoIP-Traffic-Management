#ifndef PACKET_LOSS_CONCEALER_H
#define PACKET_LOSS_CONCEALER_H

#include "Rtp.h"
#include "Codec.h"
#include <memory>
#include <cstdint>
#include <string_view>

namespace VTM
{
    namespace PacketHandler
    {
        class PlcHandler
        {
        public:
            // === Type Aliases ===
            using RtpHeader = PacketParser::RtpPacket::RtpHeader;

        public:
            // === Lifecycle ===
            PlcHandler(uint32_t ssrc, std::string_view codec);
            ~PlcHandler() = default;

        public:
            // === Public API ===
            std::shared_ptr<std::vector<uint8_t>> GetPacket(uint16_t sequence_number, uint32_t timestamp, uint32_t samples);
            void SetSsrc(uint32_t ssrc) noexcept;

        private:
            // === Internal Helpers ===
            size_t CalculatePayloadSize(uint32_t samples) const noexcept;

        private:
            // === Internal State ===
            RtpHeader header_;
            const AudioTranscoding::CodecInfo& codec_;
        };
    }
}

#endif // PACKET_LOSS_CONCEALER_H
