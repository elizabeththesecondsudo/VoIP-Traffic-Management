#include "OpusTranscoder.h"
#include "Codec.h"
#include "Logger.h"

namespace VTM
{
    namespace AudioTranscoding
    {
        OpusTranscoder::OpusTranscoder()
        {
            initialize();
        }

        OpusTranscoder::~OpusTranscoder() noexcept
        {
            cleanup();
        }

        OpusTranscoder::OpusTranscoder(OpusTranscoder&& other) noexcept
            : encoder_state_(other.encoder_state_), decoder_state_(other.decoder_state_)
        {
            other.encoder_state_ = nullptr;
            other.decoder_state_ = nullptr;
        }

        OpusTranscoder& OpusTranscoder::operator=(OpusTranscoder&& other) noexcept
        {
            if (this != &other)
            {
                cleanup();

                encoder_state_ = other.encoder_state_;
                decoder_state_ = other.decoder_state_;

                other.encoder_state_ = nullptr;
                other.decoder_state_ = nullptr;
            }

            return *this;
        }

        void OpusTranscoder::encode(std::vector<uint8_t>& encoded_audio, std::span<const int16_t> linear_pcm_audio)
        {
            static constexpr size_t kMaxPacketSize = 1275; // Worst-case packet size for Opus (RFC6716) is 1275 bytes per frame + headers

            encoded_audio.resize(kMaxPacketSize);

            const int encoded_bytes = opus_encode(
                encoder_state_,
                linear_pcm_audio.data(),
                kFrameSize,
                encoded_audio.data(),
                static_cast<opus_int32>(kMaxPacketSize)
            );

            if (encoded_bytes < 0)
            {
                LOG_ERROR("Opus encoding failed: ");
                LOG_ERROR(opus_strerror(encoded_bytes));
                encoded_audio.clear();
                return;
            }

            encoded_audio.resize(encoded_bytes);
        }

        void OpusTranscoder::decode(std::span<const uint8_t> encoded_audio, std::vector<int16_t>& linear_pcm_audio)
        {
            constexpr int kUseFec = 0;
            const int max_samples = kFrameSize * kMonoChannels; // per channel

            linear_pcm_audio.resize(max_samples);

            const int decoded_samples = opus_decode(
                decoder_state_,
                encoded_audio.data(),
                static_cast<opus_int32>(encoded_audio.size()),
                linear_pcm_audio.data(),
                kFrameSize,
                kUseFec
            );

            if (decoded_samples < 0)
            {
                LOG_ERROR("Opus decoding failed: ");
                LOG_ERROR(opus_strerror(decoded_samples));
                linear_pcm_audio.clear();
                return;
            }

            linear_pcm_audio.resize(static_cast<size_t>(decoded_samples) * kMonoChannels);
        }

        uint8_t OpusTranscoder::payload_type()
        {
            return static_cast<uint8_t>(PayloadType::Opus);
        }

        int OpusTranscoder::bitrate()
        {
            return static_cast<int>(Bitrate::Opus);
        }

        int OpusTranscoder::sampling_rate()
        {
            return kSampleRate;
        }

        std::string_view OpusTranscoder::name()
        {
            return "Opus";
        }

        void OpusTranscoder::initialize()
        {
            int error{};

            encoder_state_ = opus_encoder_create(kSampleRate, kMonoChannels, OPUS_APPLICATION_VOIP, &error);
            if (error != OPUS_OK)
            {
                LOG_FATAL("Opus encoder creation failed: ");
                LOG_FATAL(opus_strerror(error));
                throw std::bad_alloc();
            }

            opus_encoder_ctl(encoder_state_, OPUS_SET_BANDWIDTH(OPUS_BANDWIDTH_NARROWBAND)); // 8kHz NB
            opus_encoder_ctl(encoder_state_, OPUS_SET_SIGNAL(OPUS_SIGNAL_VOICE)); // optimize for speech
            opus_encoder_ctl(encoder_state_, OPUS_SET_BITRATE(bitrate())); // rules-config bitrate
            opus_encoder_ctl(encoder_state_, OPUS_SET_VBR(0)); // disable VBR for RTP stability
            opus_encoder_ctl(encoder_state_, OPUS_SET_COMPLEXITY(5));

            decoder_state_ = opus_decoder_create(kSampleRate, kMonoChannels, &error);
            if (error != OPUS_OK)
            {
                LOG_FATAL("Opus decoder creation failed: ");
                LOG_FATAL(opus_strerror(error));
                cleanup();
                throw std::bad_alloc();
            }
        }

        void OpusTranscoder::cleanup() noexcept
        {
            if (encoder_state_)
            {
                opus_encoder_destroy(encoder_state_);
                encoder_state_ = nullptr;
            }
            if (decoder_state_)
            {
                opus_decoder_destroy(decoder_state_);
                decoder_state_ = nullptr;
            }
        }
    }
}
