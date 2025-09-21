#ifndef TRANSCODER_H
#define TRANSCODER_H

#include <vector>
#include <span>

namespace VTM
{
    namespace AudioTranscoding
    {
        class Transcoder
        {
        public:
            virtual ~Transcoder() noexcept = default;
            virtual void encode(std::vector<uint8_t>& encoded_audio, std::span<const int16_t> linear_pcm_audio) = 0;
            virtual void decode(std::span<const uint8_t> encoded_audio, std::vector<int16_t>& linear_pcm_audio) = 0;
        };
    }
}

#endif // !TRANSCODER_H
