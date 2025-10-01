#ifndef SPEEX_TRANSCODER_H
#define SPEEX_TRANSCODER_H

#include <speex/speex.h>
#include "Transcoder.h"

namespace VTM
{
    namespace AudioTranscoding
    {
        class SpeexTranscoder final : public Transcoder
        {
        public:
            // === Constants ===
            static constexpr inline size_t kFrameSize = 160; // 20ms 8kHz per channel

        public:
            // === Constructors / Destructors ===
            SpeexTranscoder();
            ~SpeexTranscoder() noexcept override final;

        public:
            // === Deleted Copy Operations ===
            SpeexTranscoder(const SpeexTranscoder&) = delete;
            SpeexTranscoder& operator=(const SpeexTranscoder&) = delete;

        public:
            // === Move Operations ===
            SpeexTranscoder(SpeexTranscoder&& other) noexcept;
            SpeexTranscoder& operator=(SpeexTranscoder&& other) noexcept;

        public:
            // === Public API ===
            void Encode(std::vector<uint8_t>& encoded_audio, std::span<const int16_t> linear_pcm_audio) override;
            void Decode(std::span<const uint8_t> encoded_audio, std::vector<int16_t>& linear_pcm_audio) override;
            const CodecInfo& Info() const noexcept override;

        private:
            // === Internal Helpers ===
            void Initialize();
            void Cleanup() noexcept;

        private:
            // === Internal State ===
            void* encoder_state_ = nullptr;
            void* decoder_state_ = nullptr;
            SpeexBits encoder_bits_;
            SpeexBits decoder_bits_;
        };
    }
}

#endif // SPEEX_TRANSCODER_H
