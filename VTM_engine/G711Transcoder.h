#ifndef G711_TRANSCODER_H
#define G711_TRANSCODER_H
#include "Transcoder.h"
#include <array>

namespace VTM
{
    namespace AudioTranscoding
    {
        class G711Transcoder : public Transcoder<G711Transcoder>
        {
        public:
            static constexpr size_t SEGMENT_COUNT = 8;
            static constexpr size_t ALAW_DECODE_TABLE_SIZE = 65536;  // 16-bit input space
            static constexpr size_t ALAW_ENCODE_TABLE_SIZE = 256;    // 8-bit output space

            static constexpr int16_t SEG_SHIFT = 4;
            static constexpr int16_t QUANT_MASK = 0x0F;
            static constexpr int16_t SEG_MASK = 0x70;
            static constexpr int16_t SIGN_BIT = 0x80;
            static constexpr std::array<int16_t, SEGMENT_COUNT> SEGMENTS_UPPER_BOUNDS =
            { 0x1F, 0x3F, 0x7F, 0xFF, 0x1FF, 0x3FF, 0x7FF, 0xFFF };

            G711Transcoder() = default;
            ~G711Transcoder() = default;
            void compress(std::vector<uint8_t>&, const std::vector<int16_t>&);
            void decompress(const std::vector<uint8_t>&, std::vector<int16_t>&);
            static void initialize_alaw_lookup_tables();

            static uint8_t get_payload_type();
            static int get_bitrate();
            static int get_sampling_rate();

        private:
            static uint8_t linear_to_alaw(int16_t);
            static int16_t alaw_to_linear(uint8_t);
            static void generate_alaw_lookup_table();
            static void generate_pcm_lookup_table();

            static std::array<uint8_t, ALAW_DECODE_TABLE_SIZE> s_alawLookupTable;
            static std::array<uint16_t, ALAW_ENCODE_TABLE_SIZE> s_pcmLookupTable;
        };

    }
}


#endif // !G711_TRANSCODER_H