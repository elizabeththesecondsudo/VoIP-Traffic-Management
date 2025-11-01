#ifndef SPEEX_TRANSCODER_H
#define SPEEX_TRANSCODER_H

#include <speex/speex.h>
#include <memory>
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
            // === Lifecycle ===
            SpeexTranscoder();
            ~SpeexTranscoder() noexcept override = default;

        public:
            // === Copy and Move Operations ===
            SpeexTranscoder(const SpeexTranscoder&) = delete;
            SpeexTranscoder& operator=(const SpeexTranscoder&) = delete;
            SpeexTranscoder(SpeexTranscoder&& other) noexcept = default;
            SpeexTranscoder& operator=(SpeexTranscoder&& other) noexcept = default;

        public:
            // === Public API ===
            void Encode(std::vector<uint8_t>& encoded_audio, std::span<const int16_t> linear_pcm_audio) override;
            void Decode(std::span<const uint8_t> encoded_audio, std::vector<int16_t>& linear_pcm_audio) override;
            const CodecInfo& GetInfo() const noexcept override;

        private:
            // === Nested types ===
            class SpeexBitsWrapper 
            {
            public:
                // === Lifecycle ===
                SpeexBitsWrapper() { speex_bits_init(&bits_); }
                ~SpeexBitsWrapper() { speex_bits_destroy(&bits_); }

            public:
                // === Deleted Copy ===
                SpeexBitsWrapper(const SpeexBitsWrapper&) = delete;
                SpeexBitsWrapper& operator=(const SpeexBitsWrapper&) = delete;

            public:
                // === Move Operations ===
                SpeexBitsWrapper(SpeexBitsWrapper&& other) noexcept 
                    :bits_(other.bits_)
                {
                    speex_bits_init(&other.bits_);
                }

                SpeexBitsWrapper& operator=(SpeexBitsWrapper&& other) noexcept
                {
                    if (this != &other) 
                    {
                        speex_bits_destroy(&bits_);
                        bits_ = other.bits_;
                        speex_bits_init(&other.bits_);
                    }

                    return *this;
                }

            public:
                // === Operators ===
                operator SpeexBits*() { return &bits_; }
                operator const SpeexBits*() const { return &bits_; }

            private:
                // === Internal State ===
                SpeexBits bits_;
            };

        private:
            // === Custom deleters ===
            static void DestroySpeexEncoder(void* ptr);
            static void DestroySpeexDecoder(void* ptr);

        private:
            // === Internal State ===
            std::unique_ptr<void, decltype(&DestroySpeexEncoder)> encoder_state_{ nullptr, &DestroySpeexEncoder };
            std::unique_ptr<void, decltype(&DestroySpeexDecoder)> decoder_state_{ nullptr, &DestroySpeexDecoder };
            SpeexBitsWrapper encoder_bits_;
            SpeexBitsWrapper decoder_bits_;
        };
    }
}

#endif // SPEEX_TRANSCODER_H
