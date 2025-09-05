#ifndef CODEC_H
#define CODEC_H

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

        enum class Bitrate
        {
            Ulaw = 64000,
            Alaw = 64000,
            Speex = 15000,
            Opus = 16000
        };

        inline std::string_view codec_name(PayloadType pt)
        {
            switch (pt)
            {
            case PayloadType::Ulaw: return "Ulaw"; break;
            case PayloadType::Alaw: return "Alaw"; break;
            case PayloadType::Speex: return "Speex"; break;
            case PayloadType::Opus:  return "Opus"; break;
            default: return "Unknown"; break;
            }
        }
    }
}

#endif // !CODEC_H
