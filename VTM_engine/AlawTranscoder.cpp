#include <algorithm>
#include <mutex>
#include "AlawTranscoder.h"
#include "G711Constants.h"

namespace VTM
{
    namespace AudioTranscoding
    {
        std::array<uint8_t, 65536> AlawTranscoder::linear_to_alaw_lut_;
        std::array<uint16_t, 256> AlawTranscoder::alaw_to_linear_lut_;

        namespace
        {
            constexpr inline std::array<int16_t, 8> kSegmentThresholds =
            { 0x1F, 0x3F, 0x7F, 0xFF, 0x1FF, 0x3FF, 0x7FF, 0xFFF };
        }

        void AlawTranscoder::Encode(std::vector<uint8_t>& encoded_audio, std::span<const int16_t> linear_pcm_audio)
        {
            InitializeLookupTables();
            encoded_audio.resize(linear_pcm_audio.size());

            std::transform
            (
                linear_pcm_audio.begin(), linear_pcm_audio.end(), encoded_audio.begin(),
                [](int16_t pcm_value) -> uint8_t
                {
                    const uint16_t unsigned_pcm = static_cast<uint16_t>(pcm_value);
                    return linear_to_alaw_lut_[unsigned_pcm];
                }
            );
        }

        void AlawTranscoder::Decode(std::span<const uint8_t> encoded_audio, std::vector<int16_t>& linear_pcm_audio)
        {
            InitializeLookupTables();
            linear_pcm_audio.resize(encoded_audio.size());

            std::transform
            (
                encoded_audio.begin(), encoded_audio.end(), linear_pcm_audio.begin(),
                [](uint8_t alaw_value) -> int16_t
                {
                    return static_cast<int16_t>(alaw_to_linear_lut_[alaw_value]);
                }
            );
        }

        const CodecInfo& AlawTranscoder::Info() const noexcept
        {
            return CodecInfoByType(PayloadType::Alaw);
        }

        void AlawTranscoder::InitializeLookupTables() noexcept
        {
            static std::once_flag alaw_init_flag;
            std::call_once(alaw_init_flag, []()
                {
                    BuildLinearToAlawLut();
                    BuildAlawToLinearLut();
                });
        }

        uint8_t AlawTranscoder::LinearToAlaw(int16_t pcm_value) noexcept
        {
            uint8_t alaw_value;
            int16_t sign_mask;

            // Scale down to 13-bit magnitude
            pcm_value >>= 3;

            // Select mask based on sign and normalize magnitude
            if (pcm_value > 0)
            {
                sign_mask = 0xD5; // Positive sign pattern
            }
            else
            {
                sign_mask = 0x55; // Negative sign pattern
                pcm_value = -pcm_value - 1;
            }

            // Find segment index using upper bounds table
            const int16_t segment_index = static_cast<int16_t>(
                std::lower_bound(kSegmentThresholds.begin(), kSegmentThresholds.end(), pcm_value) - kSegmentThresholds.begin());

            if (segment_index >= kSegmentThresholds.size())
            {
                // Clamp out-of-range magnitudes to maximum
                alaw_value = static_cast<uint8_t>(0x7F ^ sign_mask);
            }
            else
            {
                // Encode segment index
                alaw_value = static_cast<uint8_t>(segment_index << G711::kSegShift);

                // Quantize sample within segment
                if (segment_index < 2)
                {
                    alaw_value |= (pcm_value >> 1) & G711::kQuantMask;
                }
                else
                {
                    alaw_value |= (pcm_value >> segment_index) & G711::kQuantMask;
                }

                // Apply sign bit and A-law pattern inversion
                alaw_value ^= sign_mask;
            }

            return alaw_value;
        }

        int16_t AlawTranscoder::AlawToLinear(uint8_t alaw_value) noexcept
        {
            // Undo bit toggle to restore true sign and magnitude pattern
            alaw_value ^= 0x55;

            // Extract quantization bits (lower 4 bits of magnitude)
            int16_t pcm_value = (alaw_value & G711::kQuantMask) << 4;

            // Extract segment index (logarithmic bucket)
            const int16_t segment_index = (alaw_value & G711::kSegMask) >> G711::kSegShift;

            // Add bias and scale according to segment
            switch (segment_index)
            {
            case 0: pcm_value += 8; break;
            case 1: pcm_value += 0x108; break;
            default: pcm_value += 0x108; pcm_value <<= (segment_index - 1); break;
            }

            // Apply sign bit (1 = positive, 0 = negative)
            pcm_value = ((alaw_value & G711::kSignBit) ? pcm_value : -pcm_value);

            return pcm_value;
        }

        void AlawTranscoder::BuildLinearToAlawLut() noexcept
        {
            for (size_t i = 0; i < linear_to_alaw_lut_.size(); ++i)
            {
                linear_to_alaw_lut_[i] = LinearToAlaw(static_cast<int16_t>(i));
            }
        }

        void AlawTranscoder::BuildAlawToLinearLut() noexcept
        {
            for (size_t i = 0; i < alaw_to_linear_lut_.size(); ++i)
            {
                alaw_to_linear_lut_[i] = static_cast<uint16_t>(AlawToLinear(static_cast<uint8_t>(i)));
            }
        }
    }
}