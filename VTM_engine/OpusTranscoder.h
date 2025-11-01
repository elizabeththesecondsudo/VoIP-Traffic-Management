#ifndef OPUS_TRANSCODER_H
#define OPUS_TRANSCODER_H

#include <opus.h>
#include <memory>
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
            // === Lifecycle ===
            OpusTranscoder();
            ~OpusTranscoder() noexcept override = default;

        public:
            // === Copy and Move operations ===
            OpusTranscoder(const OpusTranscoder&) = delete;
            OpusTranscoder& operator=(const OpusTranscoder&) = delete;
            OpusTranscoder(OpusTranscoder&&) noexcept = default;
            OpusTranscoder& operator=(OpusTranscoder&&) noexcept = default;

        public:
            // === Core API ===
            void Encode(std::vector<uint8_t>& encoded_audio, std::span<const int16_t> linear_pcm_audio) override;
            void Decode(std::span<const uint8_t> encoded_audio, std::vector<int16_t>& linear_pcm_audio) override;
            const CodecInfo& GetInfo() const noexcept override;

        private:
            // === Internal Helpers ===
            void SetEncoderParameters();

        private:
            // === Custom deleters ===
            static void DestroyOpusEncoder(OpusEncoder* ptr) noexcept;
            static void DestroyOpusDecoder(OpusDecoder* ptr) noexcept;

        private:
            // === Internal State ===
            std::unique_ptr<OpusEncoder, decltype(&DestroyOpusEncoder)> encoder_state_{ nullptr, &DestroyOpusEncoder };
            std::unique_ptr<OpusDecoder, decltype(&DestroyOpusDecoder)> decoder_state_{ nullptr, &DestroyOpusDecoder };
        };
    }
}

#endif // OPUS_TRANSCODER_H
