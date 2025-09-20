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

        const CodecInfo& codec_info(PayloadType pt);
        const CodecInfo& codec_info(const std::string& name);
        bool is_supported_payload_type(uint8_t pt);

        class AlawTranscoder;
        class UlawTranscoder;
        class SpeexTranscoder;
        class OpusTranscoder;

        template <typename T>
        const CodecInfo& codec_info_of(const T&) 
        {
            if constexpr (std::is_same_v<T, AlawTranscoder>)
            {
                return codec_info(PayloadType::Alaw);
            }
            else if constexpr (std::is_same_v<T, UlawTranscoder>)
            {
                return codec_info(PayloadType::Ulaw);
            }
            else if constexpr (std::is_same_v<T, SpeexTranscoder>)
            {
                return codec_info(PayloadType::Speex);
            }
            else if constexpr (std::is_same_v<T, OpusTranscoder>)
            {
                return codec_info(PayloadType::Opus);
            }
            else if constexpr (std::is_same_v<T, std::monostate>)
            {
                throw std::logic_error("codec_info_of() called on monostate codec");
            }
            else
            {
                static_assert(sizeof(T) == 0, "Unsupported codec type in codec_info_of");
            }
        }
    }
}

#endif // CODEC_H
