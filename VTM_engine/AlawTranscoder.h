#ifndef G711_TRANSCODER_H
#define G711_TRANSCODER_H

#include "Transcoder.h"
#include <array>

namespace VTM
{
    namespace AudioTranscoding
    {
        class AlawTranscoder final : public Transcoder
        {
        public:
            // === Constructors / Destructors ===
            AlawTranscoder() noexcept = default;
            ~AlawTranscoder() noexcept override = default;

        public:
            // === Core API ===
            void Encode(std::vector<uint8_t>& encoded_audio, std::span<const int16_t> linear_pcm_audio) override;
            void Decode(std::span<const uint8_t> encoded_audio, std::vector<int16_t>& linear_pcm_audio) override;
            const CodecInfo& GetInfo() const noexcept override;

        public:
            // === Static Initialization ===
            static void InitializeLookupTables() noexcept;

        private:
            // === Lookup Table Builders ===
            static uint8_t LinearToAlaw(int16_t pcm_value) noexcept;
            static int16_t AlawToLinear(uint8_t alaw_value) noexcept;
            static void BuildLinearToAlawLut() noexcept;
            static void BuildAlawToLinearLut() noexcept;

        private:
            // === Static Lookup Tables ===
            static std::array<uint8_t, 65536> linear_to_alaw_lut_;  // 16-bit input space
            static std::array<uint16_t, 256> alaw_to_linear_lut_;   // 8-bit output space
        };
    }
}

#endif // G711_TRANSCODER_H
