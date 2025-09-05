#ifndef ULAW_TRANSCODER_H
#define ULAW_TRANSCODER_H

#include "Transcoder.h"
#include <array>

namespace VTM
{
    namespace AudioTranscoding
    {
        class UlawTranscoder : public Transcoder<UlawTranscoder>
        {
        public:
            UlawTranscoder() noexcept = default;
            ~UlawTranscoder() noexcept = default;

            void encode(std::vector<uint8_t>& encoded_audio, std::span<const int16_t> linear_pcm_audio);
            void decode(std::span<const uint8_t> encoded_audio, std::vector<int16_t>& linear_pcm_audio);
            static void initialize_lookup_tables() noexcept;

            static uint8_t payload_type();
            static int bitrate();
            static int sampling_rate();
            static std::string_view name();

        private:
            static uint8_t linear_to_ulaw(int16_t pcm_value) noexcept;
            static int16_t ulaw_to_linear(uint8_t ulaw_value) noexcept;
            static void build_linear_to_ulaw_lut() noexcept;
            static void build_ulaw_to_linear_lut() noexcept;

            static std::array<uint8_t, 65536> linear_to_ulaw_lut_; // 16-bit input space
            static std::array<uint16_t, 256> ulaw_to_linear_lut_; // 8-bit output space
        };
    }
}

#endif // !ULAW_TRANSCODER_H
