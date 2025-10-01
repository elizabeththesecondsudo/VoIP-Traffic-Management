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
            case PayloadType::Ulaw: return UlawTranscoder{};
            case PayloadType::Alaw: return AlawTranscoder{};
            case PayloadType::Speex: return SpeexTranscoder{};
            case PayloadType::Opus: return OpusTranscoder{};
            default:
                LOG_WARNING("CodecFactory: unsupported codec, returning monostate");
                return std::monostate{};
            }
        }
    }
}