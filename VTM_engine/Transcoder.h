#ifndef TRANSCODER_H
#define TRANSCODER_H

#include <vector>
#include <span>
#include "Codec.h"

namespace VTM
{
    namespace AudioTranscoding
    {
        class Transcoder
        {
        public:
            // === Constructors / Destructors ===
            Transcoder() noexcept = default;
            virtual ~Transcoder() noexcept = default;

        public:
            // === Core API ===
            virtual void Encode(std::vector<uint8_t>& encoded_audio, std::span<const int16_t> linear_pcm_audio) = 0;
            virtual void Decode(std::span<const uint8_t> encoded_audio, std::vector<int16_t>& linear_pcm_audio) = 0;
            virtual const CodecInfo& GetInfo() const noexcept = 0;
        };
    }
}

#endif // TRANSCODER_H
