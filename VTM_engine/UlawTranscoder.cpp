#include <algorithm>
#include <mutex>
#include "Codec.h"
#include "G711Constants.h"
#include "UlawTranscoder.h"

namespace VTM
{
    namespace AudioTranscoding
    {
        std::array<uint8_t, 65536> UlawTranscoder::linear_to_ulaw_lut_;
        std::array<uint16_t, 256> UlawTranscoder::ulaw_to_linear_lut_;

        namespace
        {
            static constexpr std::array<int16_t, 8> kSegmentThresholds = 
            { 0x000F, 0x001F, 0x003F, 0x007F, 0x00FF, 0x01FF, 0x03FF, 0x07FF };
        }

        void UlawTranscoder::encode(std::vector<uint8_t>& encoded_audio, std::span<const int16_t> linear_pcm_audio) 
        {
            initialize_lookup_tables();
            encoded_audio.resize(linear_pcm_audio.size());

            std::transform
            (
                linear_pcm_audio.begin(), linear_pcm_audio.end(), encoded_audio.begin(),
                [](int16_t pcm_value) -> uint8_t
                {
                    const uint16_t unsigned_pcm = static_cast<uint16_t>(pcm_value);
                    return linear_to_ulaw_lut_[unsigned_pcm];
                }
            );
        }

        void UlawTranscoder::decode(std::span<const uint8_t> encoded_audio, std::vector<int16_t>& linear_pcm_audio)
        {
            initialize_lookup_tables();
            linear_pcm_audio.resize(encoded_audio.size());

            std::transform
            (
                encoded_audio.begin(), encoded_audio.end(), linear_pcm_audio.begin(),
                [](uint8_t ulaw_value) -> int16_t
                {
                    return static_cast<int16_t>(ulaw_to_linear_lut_[ulaw_value]);
                }
            );
        }

        uint8_t UlawTranscoder::payload_type()
        {
            return static_cast<uint8_t>(PayloadType::Ulaw);
        }

        int UlawTranscoder::bitrate()
        {
            return codec_bitrate(PayloadType::Ulaw);
        }

        int UlawTranscoder::sampling_rate()
        {
            return kSampleRate;
        }

        std::string_view UlawTranscoder::name()
        {
            return "Ulaw";
        }

        void UlawTranscoder::initialize_lookup_tables() noexcept
        {
            static std::once_flag ulaw_init_flag;
            std::call_once(ulaw_init_flag, []()
                {
                    build_linear_to_ulaw_lut();
                    build_ulaw_to_linear_lut();
                });
        }

        uint8_t UlawTranscoder::linear_to_ulaw(int16_t pcm_value) noexcept
        {
            uint8_t ulaw_value;
            int16_t sign_mask;

            pcm_value >>= 2;

            /* Get the sign and the magnitude of the value. */
            if (pcm_value < 0) 
            {
                pcm_value = -pcm_value;
                sign_mask = 0x7F;
            }
            else
            {
                sign_mask = 0xFF;
            }

            /* clip the magnitude */
            if (pcm_value > G711::kClip)
            {
                pcm_value = G711::kClip;
            }

            pcm_value += (G711::kBias >> 2);

            /* Convert the scaled magnitude to segment number. */
            const int16_t segment_index = static_cast<int16_t>(
                std::lower_bound(kSegmentThresholds.begin(), kSegmentThresholds.end(), pcm_value) - kSegmentThresholds.begin());

            /*
            * Combine the sign, segment, quantization bits;
            * and complement the code word.
            */
            if (segment_index >= kSegmentThresholds.size())
            {
                // Clamp out-of-range magnitudes to maximum
                ulaw_value = static_cast<uint8_t>(0x7F ^ sign_mask);
            }
            else
            {
                ulaw_value = (segment_index << 4) | ((pcm_value >> (segment_index + 1)) & G711::kQuantMask);
                ulaw_value ^= sign_mask;
            }

            return ulaw_value;
        }

        int16_t UlawTranscoder::ulaw_to_linear(uint8_t ulaw_value) noexcept
        {
            /* Complement to obtain normal u-law value. */
            ulaw_value = ~ulaw_value;

            /*
            * Extract and bias the quantization bits. Then
            * shift up by the segment number and subtract out the bias.
            */
            const uint8_t quantization = ulaw_value & G711::kQuantMask;
            const uint8_t segment_index = (ulaw_value & G711::kSegMask) >> G711::kSegShift;
            const bool is_negative = (ulaw_value & G711::kSignBit) == 0;

            int16_t pcm_value = (quantization << 3) + G711::kBias;
            pcm_value <<= segment_index;
            pcm_value =  is_negative ? (G711::kBias - pcm_value) : (pcm_value - G711::kBias);

            return pcm_value;
        }

        void UlawTranscoder::build_linear_to_ulaw_lut() noexcept 
        {
            for (size_t i = 0; i < linear_to_ulaw_lut_.size(); ++i) 
            {
                linear_to_ulaw_lut_[i] = linear_to_ulaw(static_cast<int16_t>(i));
            }
        }

        void UlawTranscoder::build_ulaw_to_linear_lut() noexcept 
        {
            for (size_t i = 0; i < ulaw_to_linear_lut_.size(); ++i) 
            {
                ulaw_to_linear_lut_[i] = static_cast<uint16_t>(ulaw_to_linear(static_cast<uint8_t>(i)));
            }
        }
    }
}