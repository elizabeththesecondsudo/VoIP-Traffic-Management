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
        class OpusTranscoder : public Transcoder<OpusTranscoder>
        {
        public:
            static constexpr int kMonoChannels = 1;
            static constexpr int kFrameSize = 160; // 20ms 8kHz per channel

            OpusTranscoder();
            ~OpusTranscoder() noexcept;
            OpusTranscoder(const OpusTranscoder& other) = delete;
            OpusTranscoder& operator=(const OpusTranscoder& other) = delete;
            OpusTranscoder(OpusTranscoder&& other) noexcept;
            OpusTranscoder& operator=(OpusTranscoder&& other) noexcept;

            void encode(std::vector<uint8_t>& encoded_audio, std::span<const int16_t> linear_pcm_audio);
            void decode(std::span<const uint8_t> encoded_audio, std::vector<int16_t>& linear_pcm_audio);

            static uint8_t payload_type();
            static int bitrate();
            static int sampling_rate();
            static std::string_view name();

        private:
            void initialize();
            void cleanup() noexcept;

            OpusEncoder* encoder_state_ = nullptr;
            OpusDecoder* decoder_state_ = nullptr;
        };
    }
}

#endif // !OPUS_TRANSCODER_H
