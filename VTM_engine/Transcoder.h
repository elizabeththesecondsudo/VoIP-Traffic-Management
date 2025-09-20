#ifndef TRANSCODER_H
#define TRANSCODER_H

#include <vector>
#include <span>
#include <string_view>

namespace VTM
{
    namespace AudioTranscoding
    {
        template<typename CodecTranscoder>
        class Transcoder
        {
        public:
            void encode(std::vector<uint8_t>& encoded_audio, std::span<const int16_t> linear_pcm_audio)
            {
                static_cast<CodecTranscoder*>(this)->encode(encoded_audio, linear_pcm_audio);
            }

            void decode(std::span<const uint8_t> encoded_audio, std::vector<int16_t>& linear_pcm_audio)
            {
                static_cast<CodecTranscoder*>(this)->decode(encoded_audio, linear_pcm_audio);
            }

        protected:
            Transcoder() = default;
            ~Transcoder() = default;
        };
    }
}


#endif // !TRANSCODER_H