#include "CodecFactory.h"
#include "Logger.h"

namespace VTM
{
    namespace AudioTranscoding
    {
        CodecVariant CodecFactory::Create(PayloadType pt)
        {
            switch (pt)
            {
            case PayloadType::Ulaw: return CodecVariant{ std::in_place_type<UlawTranscoder> };
            case PayloadType::Alaw: return CodecVariant{ std::in_place_type<AlawTranscoder> };
            case PayloadType::Speex: return CodecVariant{ std::in_place_type<SpeexTranscoder> };
            case PayloadType::Opus: return CodecVariant{ std::in_place_type<OpusTranscoder> };
            default:
                LOG_WARNING("CodecFactory: unsupported codec, returning monostate");
                return CodecVariant{ std::in_place_type<std::monostate> };
            }
        }
    }
}