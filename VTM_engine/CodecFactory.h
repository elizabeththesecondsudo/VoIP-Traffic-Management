#ifndef CODEC_FACTORY_H
#define CODEC_FACTORY_H

#include "AlawTranscoder.h"
#include "SpeexTranscoder.h"
#include "OpusTranscoder.h"
#include "UlawTranscoder.h"
#include <variant>
#include "Codec.h"

namespace VTM
{
    namespace AudioTranscoding
    {
        using CodecVariant = std::variant<std::monostate, AlawTranscoder, SpeexTranscoder, OpusTranscoder, UlawTranscoder>;

        class CodecFactory
        {
        public:
            // === Public API ===
            static CodecVariant Create(PayloadType pt);
        };
    }
}

#endif // !CODEC_FACTORY_H
