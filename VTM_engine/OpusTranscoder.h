#ifndef OPUS_TRANSCODER_H
#define OPUS_TRANSCODER_H

#include <opus.h>
#include <vector>
#include <span>
#include "Transcoder.h"

namespace VTM
{
    namespace AudioTranscoding
    {
        class OpusTranscoder : public Transcoder
        {
        public:
            static constexpr int kMonoChannels = 1;
            static constexpr int kFrameSize = 160; // 20ms 8kHz per channel

            OpusTranscoder();
            ~OpusTranscoder() noexcept override final;
            OpusTranscoder(const OpusTranscoder& other) = delete;
            OpusTranscoder& operator=(const OpusTranscoder& other) = delete;
            OpusTranscoder(OpusTranscoder&& other) noexcept;
            OpusTranscoder& operator=(OpusTranscoder&& other) noexcept;
            void encode(std::vector<uint8_t>& encoded_audio, std::span<const int16_t> linear_pcm_audio) override final;
            void decode(std::span<const uint8_t> encoded_audio, std::vector<int16_t>& linear_pcm_audio) override final;

        private:
            void initialize();
            void cleanup() noexcept;

            OpusEncoder* encoder_state_ = nullptr;
            OpusDecoder* decoder_state_ = nullptr;
        };
    }
}

#endif // !OPUS_TRANSCODER_H
