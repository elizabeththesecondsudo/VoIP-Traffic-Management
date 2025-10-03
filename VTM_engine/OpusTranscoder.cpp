#include <array>
#include "OpusTranscoder.h"
#include "Logger.h"

#define OPUS_CTL_CHECK(x)                                                              \
    do                                                                                 \
    {                                                                                  \
        int err = (x);                                                                 \
        if (err != OPUS_OK)                                                            \
        {                                                                              \
            LOG_ERROR(std::format("Opus CTL failed: {}", opus_strerror(err)));         \
            throw std::runtime_error("Opus encoder configuration failed");             \
        }                                                                              \
    } while (0)

namespace VTM
{
    namespace AudioTranscoding
    {
        OpusTranscoder::OpusTranscoder()
        {
            int error;

            auto* encoder = opus_encoder_create(kSampleRate, kMonoChannels, OPUS_APPLICATION_VOIP, &error);
            if (error != OPUS_OK)
            {
                LOG_FATAL(std::format("Opus encoder creation failed: {}", opus_strerror(error)));
                throw std::bad_alloc();
            }

            auto* decoder = opus_decoder_create(kSampleRate, kMonoChannels, &error);
            if (error != OPUS_OK)
            {
                LOG_FATAL(std::format("Opus decoder creation failed: {}", opus_strerror(error)));
                opus_encoder_destroy(encoder);
                throw std::bad_alloc();
            }

            encoder_state_.reset(encoder);
            decoder_state_.reset(decoder);

            SetEncoderParameters();
            LOG_INFO("in OpusTranscoder::OpusTranscoder()");
        }

        void OpusTranscoder::Encode(std::vector<uint8_t>& encoded_audio, std::span<const int16_t> linear_pcm_audio)
        {
            // --- Max possible Opus frame size (RFC6716: 1275 bytes per frame) ---
            constexpr size_t kMaxPacketSize = 1275;
            std::array<uint8_t, kMaxPacketSize> buffer = { 0 };

            // Encodes PCM samples into a compressed Opus frame.
            const int encoded_bytes = opus_encode(
                encoder_state_.get(),            
                linear_pcm_audio.data(),         
                kFrameSize,                      
                buffer.data(),
                static_cast<opus_int32>(kMaxPacketSize) 
            );

            // === Error handling ===
            if (encoded_bytes < 0)
            {
                LOG_ERROR(std::format("Opus encoding failed: {}", opus_strerror(encoded_bytes)));
                encoded_audio.clear();
                return;
            }

            // Trim vector to actual encoded length
            encoded_audio.assign(buffer.begin(), buffer.begin() + encoded_bytes);
        }

        void OpusTranscoder::Decode(std::span<const uint8_t> encoded_audio, std::vector<int16_t>& linear_pcm_audio)
        {
            constexpr int kUseFec = 0; // Disable Forward Error Correction 
            constexpr int kMaxSamples = kFrameSize * kMonoChannels; 
            std::array<int16_t, kMaxSamples> buffer = { 0 };

            // === Perform decoding ===
            const int decoded_samples = opus_decode(
                decoder_state_.get(),
                encoded_audio.data(),
                static_cast<opus_int32>(encoded_audio.size()),
                buffer.data(),
                kFrameSize,
                kUseFec
            );

            // === Error handling ===
            if (decoded_samples < 0)
            {
                LOG_ERROR(std::format("Opus decoding failed: {}", opus_strerror(decoded_samples)));
                linear_pcm_audio.clear();
                return;
            }

            // Adjust the output vector to the actual number of decoded samples
            linear_pcm_audio.assign(buffer.begin(), buffer.begin() + decoded_samples);
        }

        const CodecInfo& OpusTranscoder::Info() const noexcept
        {
            return CodecInfoByType(PayloadType::Opus);
        }

        void OpusTranscoder::SetEncoderParameters()
        {
            // Set narrowband bandwidth (8 kHz sample rate)
            OPUS_CTL_CHECK(opus_encoder_ctl(encoder_state_.get(), OPUS_SET_BANDWIDTH(OPUS_BANDWIDTH_NARROWBAND))); 
            // Optimize encoder for voice input
            OPUS_CTL_CHECK(opus_encoder_ctl(encoder_state_.get(), OPUS_SET_SIGNAL(OPUS_SIGNAL_VOICE))); 
            // Set target bitrate according to codec info
            OPUS_CTL_CHECK(opus_encoder_ctl(encoder_state_.get(), OPUS_SET_BITRATE(CodecInfoByType(PayloadType::Opus).bitrate)));
            // Disable variable bitrate to keep RTP packet sizes stable
            OPUS_CTL_CHECK(opus_encoder_ctl(encoder_state_.get(), OPUS_SET_VBR(0))); 
            // Set encoder complexity (tradeoff between CPU and quality)
            OPUS_CTL_CHECK(opus_encoder_ctl(encoder_state_.get(), OPUS_SET_COMPLEXITY(5)));
        }

        void OpusTranscoder::DestroyOpusEncoder(OpusEncoder* ptr) noexcept
        {
            if (ptr)
            {
                opus_encoder_destroy(ptr);
            }
        }

        void OpusTranscoder::DestroyOpusDecoder(OpusDecoder* ptr) noexcept
        {
            if (ptr)
            {
                opus_decoder_destroy(ptr);
            }
        }
    }
}
