#include "SpeexTranscoder.h"
#include "Codec.h"
#include "Logger.h"

namespace VTM
{
	namespace AudioTranscoding
	{
		SpeexTranscoder::SpeexTranscoder()
		{
			initialize();
		}

		SpeexTranscoder::~SpeexTranscoder() noexcept
		{
			cleanup();
		}

		SpeexTranscoder::SpeexTranscoder(SpeexTranscoder&& other) noexcept
			: encoder_state_(other.encoder_state_),
			decoder_state_(other.decoder_state_),
			encoder_bits_(other.encoder_bits_),
			decoder_bits_(other.decoder_bits_)
		{
			other.encoder_state_ = nullptr;
			other.decoder_state_ = nullptr;
			speex_bits_init(&other.encoder_bits_);
			speex_bits_init(&other.decoder_bits_);
		}

		SpeexTranscoder& SpeexTranscoder::operator=(SpeexTranscoder&& other) noexcept
		{
			if (this != &other)
			{
				cleanup();

				encoder_state_ = other.encoder_state_;
				decoder_state_ = other.decoder_state_;
				encoder_bits_ = other.encoder_bits_;
				decoder_bits_ = other.decoder_bits_;

				other.encoder_state_ = nullptr;
				other.decoder_state_ = nullptr;
				speex_bits_init(&other.encoder_bits_);
				speex_bits_init(&other.decoder_bits_);
			}
			return *this;
		}

		void SpeexTranscoder::encode(std::vector<uint8_t>& encoded_audio, std::span<const int16_t> linear_pcm_audio)
		{
			encoded_audio.clear();
			std::array<int16_t, kFrameSize> frame_data = { 0 };
			const size_t total_samples = linear_pcm_audio.size();

			for (size_t offset = 0; offset < total_samples; offset += kFrameSize)
			{
				/* Copy up to 160 samples (zero-pad remainder frame) */
				const size_t samples_to_copy = std::min(kFrameSize, total_samples - offset);
				std::copy_n(linear_pcm_audio.begin() + offset, samples_to_copy, frame_data.begin());
				std::fill(frame_data.begin() + samples_to_copy, frame_data.end(), 0);
				/* Reset bit-packer and encode one frame */
				speex_bits_reset(&encoder_bits_);
				speex_encode_int(encoder_state_, frame_data.data(), &encoder_bits_); //The encoded bits are now inside encode_bits_.
				/* Append the frame to the output vector */
				const size_t encoded_bytes = speex_bits_nbytes(&encoder_bits_); //Query the number of encoded bytes
				const size_t old_size = encoded_audio.size();

				encoded_audio.resize(old_size + encoded_bytes);

				const int written = speex_bits_write(
					&encoder_bits_,
					reinterpret_cast<char*>(encoded_audio.data() + old_size),
					encoded_bytes
				);

				encoded_audio.resize(old_size + written);
			}
		}

		void SpeexTranscoder::decode(std::span<const uint8_t> encoded_audio, std::vector<int16_t>& linear_pcm_audio)
		{
			constexpr int kNoError = 0;
			constexpr int kEndOfStream = -1;
			constexpr int kCorruptStream = -2;

			/* Load the whole stream into libspeex bit-buffer */
			speex_bits_read_from(&decoder_bits_, reinterpret_cast<const char*>(encoded_audio.data()), encoded_audio.size());
			std::array<int16_t, kFrameSize> temp_frame = { 0 }; // per-frame PCM buffer
			bool is_processing = true;
			linear_pcm_audio.clear();

			while (is_processing)
			{
				std::fill(temp_frame.begin(), temp_frame.end(), 0);
				int ret = speex_decode_int(decoder_state_, &decoder_bits_, temp_frame.data());
				switch (ret)
				{
				case kNoError: 
					linear_pcm_audio.insert(linear_pcm_audio.end(), temp_frame.begin(), temp_frame.end());
					break;
				case kEndOfStream:
					is_processing = false;
					break;
				case kCorruptStream:  
					is_processing = false;
					std::fill(temp_frame.begin(), temp_frame.end(), 0);
					linear_pcm_audio.insert(linear_pcm_audio.end(), temp_frame.begin(), temp_frame.end());
					break;
				}
			}
		}

		uint8_t SpeexTranscoder::payload_type()
		{
			return static_cast<uint8_t>(PayloadType::Speex);
		}

		int SpeexTranscoder::bitrate()
		{
			return codec_bitrate(PayloadType::Speex);
		}

		int SpeexTranscoder::sampling_rate()
		{
			return kSampleRate;
		}

		std::string_view SpeexTranscoder::name()
		{
			return "Speex";
		}

		void SpeexTranscoder::initialize()
		{
			encoder_state_ = speex_encoder_init(&speex_nb_mode);
			if (!encoder_state_)
			{
				LOG_FATAL("Failed to initialize Speex encoder");
				throw std::bad_alloc();
			}

			decoder_state_ = speex_decoder_init(&speex_nb_mode);
			if (!decoder_state_)
			{
				LOG_FATAL("Failed to initialize Speex decoder");
				speex_encoder_destroy(encoder_state_);
				throw std::bad_alloc();
			}

			speex_bits_init(&encoder_bits_);
			speex_bits_init(&decoder_bits_);
		}

		void SpeexTranscoder::cleanup() noexcept
		{
			if (encoder_state_)
			{
				speex_encoder_destroy(encoder_state_);
				encoder_state_ = nullptr;
			}

			if (decoder_state_)
			{
				speex_decoder_destroy(decoder_state_);
				decoder_state_ = nullptr;
			}

			speex_bits_destroy(&encoder_bits_);
			speex_bits_destroy(&decoder_bits_);
		}
	}
}