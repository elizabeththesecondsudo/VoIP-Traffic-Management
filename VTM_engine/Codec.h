#ifndef CODEC_H
#define CODEC_H

namespace VTM
{
    namespace AudioTranscoding
    {
        enum class PayloadType
        {
            G711_alaw = 8,
            Speex_nb = 97
        };

        enum class Bitrate
        {
            G711_alaw = 64000,
            Speex_nb = 15000
        };

        constexpr inline int kSampleRate = 8000;
        constexpr inline int kConversionFactor = kSampleRate / 1000;
    }
}

#endif // !CODEC_H
