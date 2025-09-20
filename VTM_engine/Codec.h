#ifndef CODEC_H
#define CODEC_H

#include "string"
#include "string_view"
#include <variant>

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

        std::string_view codec_name(PayloadType pt);
        PayloadType codec_from_string(const std::string& name);
        int codec_bitrate(PayloadType pt);
        bool is_supported_payload_type(uint8_t pt);
    }
}

#endif // !CODEC_H
