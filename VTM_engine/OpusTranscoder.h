#ifndef OPUS_TRANSCODER_H
#define OPUS_TRANSCODER_H

#include <opus.h>
#include "Transcoder.h"

namespace VTM
{
    namespace AudioTranscoding
    {
        class OpusTranscoder final : public Transcoder
        {
        public:
            // === Constants ===
            static constexpr inline int kMonoChannels = 1;
            static constexpr inline int kFrameSize = 160; // 20ms 8kHz per channel

        public:
            // === Constructors / Destructors ===
            OpusTranscoder();
            ~OpusTranscoder() noexcept override final;

        public:
            // === Deleted Copy Operations ===
            OpusTranscoder(const OpusTranscoder&) = delete;
            OpusTranscoder& operator=(const OpusTranscoder&) = delete;

        public:
            // === Move Operations ===
            OpusTranscoder(OpusTranscoder&& other) noexcept;
            OpusTranscoder& operator=(OpusTranscoder&& other) noexcept;

        public:
            // === Core API ===
            void Encode(std::vector<uint8_t>& encoded_audio, std::span<const int16_t> linear_pcm_audio) override;
            void Decode(std::span<const uint8_t> encoded_audio, std::vector<int16_t>& linear_pcm_audio) override;
            const CodecInfo& Info() const noexcept override;

        private:
            // === Internal Helpers ===
            void Initialize();
            void Cleanup() noexcept;

        private:
            // === Internal State ===
            OpusEncoder* encoder_state_ = nullptr;
            OpusDecoder* decoder_state_ = nullptr;
        };
    }
}

#endif // OPUS_TRANSCODER_H
