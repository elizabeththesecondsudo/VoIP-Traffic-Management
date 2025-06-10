#include "G711Transcoder.h"
#include "Logger.h"
#include <iostream>
#include <algorithm>
#include <mutex>

namespace VTM
{
    namespace AudioTranscoding
    {
        std::array<uint8_t, G711Transcoder::ALAW_DECODE_TABLE_SIZE> G711Transcoder::s_alawLookupTable;
        std::array<uint16_t, G711Transcoder::ALAW_ENCODE_TABLE_SIZE> G711Transcoder::s_pcmLookupTable;

        void G711Transcoder::compress(std::vector<uint8_t>& encoded_audio, const std::vector<int16_t>& linear_pcm_audio)
        {
            encoded_audio.resize(linear_pcm_audio.size());
            std::transform
            (
                linear_pcm_audio.begin(), linear_pcm_audio.end(), encoded_audio.begin(),
                [](int16_t pcm_value) -> uint8_t
                {
                    uint16_t unsigned_pcm = static_cast<uint16_t>(pcm_value);
                    return s_alawLookupTable[unsigned_pcm];
                }
            );
        }

        void G711Transcoder::decompress(const std::vector<uint8_t>& encoded_audio, std::vector<int16_t>& linear_pcm_audio)
        {
            linear_pcm_audio.resize(encoded_audio.size());
            std::transform
            (
                encoded_audio.begin(), encoded_audio.end(), linear_pcm_audio.begin(),
                [](uint8_t alaw_value) -> int16_t
                {
                    return static_cast<int16_t>(s_pcmLookupTable[alaw_value]);
                }
            );
        }

        uint8_t G711Transcoder::get_payload_type()
        {
            return PT_G711_ALAW;
        }

        int G711Transcoder::get_bitrate()
        {
            return BIT_G711_ALAW;
        }

        int G711Transcoder::get_sampling_rate()
        {
            constexpr int ALAW_SAMPLING_RATE = 8000;
            return ALAW_SAMPLING_RATE;
        }

        uint8_t G711Transcoder::linear_to_alaw(int16_t pcm_value)
        {
            uint8_t alaw_value;
            int16_t mask, segment;
            /*A-law table is defined on 13-bit input magnitude*/
            pcm_value >>= 3;
            /*Select sign mask*/
            if (pcm_value > 0)
                mask = 0xD5; // 1101 0101b
            else
            {
                mask = 0x55; // 0101 0101b
                pcm_value = -pcm_value - 1;
            }
            /* find segment */
            segment = static_cast<int16_t>(
                std::lower_bound(SEGMENTS_UPPER_BOUNDS.begin(), SEGMENTS_UPPER_BOUNDS.end(), pcm_value) -
                SEGMENTS_UPPER_BOUNDS.begin());

            if (segment >= SEGMENTS_UPPER_BOUNDS.size())
                alaw_value = static_cast<uint8_t>(0x7F ^ mask); //for out-of-range magnitudes (clamp)
            else
            {
                /*Compute quantisation bits, according to piece-wise logarithmic step-size of A-law*/
                alaw_value = static_cast<uint8_t>(segment << SEG_SHIFT);

                if (segment < 2)
                    alaw_value |= (pcm_value >> 1) & QUANT_MASK;
                else
                    alaw_value |= (pcm_value >> segment) & QUANT_MASK;
                /*XOR with mask to insert sign bit (bit 7) and toggle pattern.*/
                alaw_value ^= mask;
            }

            return alaw_value;
        }

        int16_t G711Transcoder::alaw_to_linear(uint8_t alaw_value)
        {
            int16_t pcm_value, segment;
            /*Undo the even-bit toggle, This restores the true sign and bit pattern.*/
            alaw_value ^= 0x55;
            /*Extract magnitude bits*/
            pcm_value = (alaw_value & QUANT_MASK) << 4;
            segment = (alaw_value & SEG_MASK) >> SEG_SHIFT;
            /* Add bias and scale according to segment */
            switch (segment)
            {
            case 0: pcm_value += 8; break;
            case 1: pcm_value += 0x108; break;
            default: pcm_value += 0x108; pcm_value <<= segment - 1; break;
            }
            /*sign bit (1 = positive, 0 = negative)*/
            pcm_value = ((alaw_value & SIGN_BIT) ? pcm_value : -pcm_value);

            return pcm_value;
        }

        void G711Transcoder::generate_alaw_lookup_table()
        {
            for (size_t i = 0; i < s_alawLookupTable.size(); ++i)
                s_alawLookupTable[i] = linear_to_alaw(static_cast<int16_t>(i));
        }

        void G711Transcoder::generate_pcm_lookup_table()
        {
            for (size_t i = 0; i < s_pcmLookupTable.size(); ++i)
                s_pcmLookupTable[i] = static_cast<uint16_t>(alaw_to_linear(static_cast<uint8_t>(i)));
        }

        void G711Transcoder::initialize_alaw_lookup_tables()
        {
            static std::once_flag init_flag;
            std::call_once(init_flag, []()
                {
                    generate_alaw_lookup_table();
                    generate_pcm_lookup_table();
                });
        }
    }
}