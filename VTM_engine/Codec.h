#ifndef CODEC_H
#define CODEC_H

#include <string>
#include <string_view>
#include <variant>
#include <stdexcept>

namespace VTM
{
    namespace AudioTranscoding
    {
        constexpr inline int kSampleRate = 8000;
        constexpr inline int kConversionFactor = kSampleRate / 1000;

        enum class PayloadType
        {
            Ulaw = 0,
            Alaw = 8,
            Speex = 97,
            Opus = 114
        };

        struct CodecInfo
        {
            PayloadType payload_type;
            std::string_view name;
            int bitrate;
            int sample_rate;
        };

        const CodecInfo& CodecInfoByType(PayloadType payload_type);
        const CodecInfo& CodecInfoByName(std::string_view name);
        bool IsSupportedPayloadType(uint8_t payload_type);
        bool IsSupportedCodecName(std::string_view name);

        class AlawTranscoder;
        class UlawTranscoder;
        class SpeexTranscoder;
        class OpusTranscoder;

        template <typename T>
        const CodecInfo& CodecInfoOf(const T&)
        {
            if constexpr (std::is_same_v<T, AlawTranscoder>) return CodecInfoByType(PayloadType::Alaw);
            else if constexpr (std::is_same_v<T, UlawTranscoder>) return CodecInfoByType(PayloadType::Ulaw);
            else if constexpr (std::is_same_v<T, SpeexTranscoder>) return CodecInfoByType(PayloadType::Speex);
            else if constexpr (std::is_same_v<T, OpusTranscoder>) return CodecInfoByType(PayloadType::Opus);
            else if constexpr (std::is_same_v<T, std::monostate>) throw std::logic_error("CodecInfoOf() called on monostate codec");
            else static_assert(sizeof(T) == 0, "Unsupported codec type in CodecInfoOf");
        }
    }
}

#endif // CODEC_H
