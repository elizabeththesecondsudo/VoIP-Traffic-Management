#ifndef G711_TRANSCODER_H
#define G711_TRANSCODER_H

#include "Transcoder.h"
#include <array>

namespace VTM
{
    namespace AudioTranscoding
    {
        class AlawTranscoder : public Transcoder<AlawTranscoder>
        {
        public:
            AlawTranscoder() noexcept = default;
            ~AlawTranscoder() noexcept = default;

            void encode(std::vector<uint8_t>& encoded_audio, std::span<const int16_t> linear_pcm_audio);
            void decode(std::span<const uint8_t> encoded_audio, std::vector<int16_t>& linear_pcm_audio);
            static void initialize_lookup_tables() noexcept;

            static uint8_t payload_type();
            static int bitrate();
            static int sampling_rate();
            static std::string_view name();

        private:
            static uint8_t linear_to_alaw(int16_t pcm_value) noexcept;
            static int16_t alaw_to_linear(uint8_t alaw_value) noexcept;
            static void build_linear_to_alaw_lut() noexcept;
            static void build_alaw_to_linear_lut() noexcept;

            static std::array<uint8_t, 65536> linear_to_alaw_lut_; // 16-bit input space
            static std::array<uint16_t, 256> alaw_to_linear_lut_; // 8-bit output space
        };
    }
}

#endif // !G711_TRANSCODER_H
