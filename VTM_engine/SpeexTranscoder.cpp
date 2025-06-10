#include "SpeexTranscoder.h"
#include "Logger.h"
#include <memory>
#include <iostream>
#include <string>
#include <mutex>

namespace VTM
{
	namespace AudioTranscoding
	{
		SpeexTranscoder::SpeexTranscoder()
		{
			initialize();
		}

		SpeexTranscoder::~SpeexTranscoder()
		{
			cleanup();
		}

		SpeexTranscoder::SpeexTranscoder(const SpeexTranscoder& other)
		{
			initialize();
			copy_speex_bits(m_encodeBits, other.m_encodeBits);
			copy_speex_bits(m_decodeBits, other.m_decodeBits);
		}

		SpeexTranscoder::SpeexTranscoder(SpeexTranscoder&& other) noexcept
			: m_encodeState(other.m_encodeState),
			m_decodeState(other.m_decodeState),
			m_encodeBits(other.m_encodeBits),
			m_decodeBits(other.m_decodeBits)
		{
			other.m_encodeState = nullptr;
			other.m_decodeState = nullptr;
			memset(&other.m_encodeBits, 0, sizeof(SpeexBits));
			memset(&other.m_decodeBits, 0, sizeof(SpeexBits));
		}

		SpeexTranscoder& SpeexTranscoder::operator=(const SpeexTranscoder& other)
		{
			if (this != &other)
			{
				cleanup();
				initialize();
				copy_speex_bits(m_encodeBits, other.m_encodeBits);
				copy_speex_bits(m_decodeBits, other.m_decodeBits);
			}
			return *this;
		}

		SpeexTranscoder& SpeexTranscoder::operator=(SpeexTranscoder&& other) noexcept
		{
			if (this != &other)
			{
				cleanup();

				m_encodeState = other.m_encodeState;
				m_decodeState = other.m_decodeState;
				m_encodeBits = other.m_encodeBits;
				m_decodeBits = other.m_decodeBits;

				other.m_encodeState = nullptr;
				other.m_decodeState = nullptr;
				memset(&other.m_encodeBits, 0, sizeof(SpeexBits));
				memset(&other.m_decodeBits, 0, sizeof(SpeexBits));
			}
			return *this;
		}

		void SpeexTranscoder::compress(std::vector<uint8_t>& encoded_audio, const std::vector<int16_t>& linear_pcm_audio)
		{
			encoded_audio.clear();
			std::array<int16_t, FRAME_SIZE> frame_data = { 0 };
			size_t total_samples = linear_pcm_audio.size();

			for (size_t offset = 0; offset < total_samples; offset += FRAME_SIZE)
			{
				/* Copy up to 160 samples (zero-pad remainder frame) */
				std::fill(frame_data.begin(), frame_data.end(), 0);
				size_t samples_to_copy = std::min(FRAME_SIZE, total_samples - offset);
				std::copy_n(linear_pcm_audio.begin() + offset, samples_to_copy, frame_data.begin());
				/* Reset bit-packer and encode one frame */
				speex_bits_reset(&m_encodeBits);
				speex_encode_int(m_encodeState, frame_data.data(), &m_encodeBits); //The encoded bits are now inside m_encodeBits.
				/* Append the frame to the output vector */
				size_t encoded_bytes = speex_bits_nbytes(&m_encodeBits); //Query the number of encoded bytes
				size_t old_size = encoded_audio.size();

				encoded_audio.resize(old_size + encoded_bytes);

				int written = speex_bits_write(
					&m_encodeBits, 
					reinterpret_cast<char*>(encoded_audio.data() + old_size),
					encoded_bytes
				);

				encoded_audio.resize(old_size + written);
			}
		}

		void SpeexTranscoder::decompress(const std::vector<uint8_t>& encoded_audio, std::vector<int16_t>& linear_pcm_audio)
		{
			/* Load the whole stream into libspeex bit-buffer */
			speex_bits_read_from(&m_decodeBits, reinterpret_cast<const char*>(encoded_audio.data()), encoded_audio.size());
			std::array<int16_t, FRAME_SIZE> temp_frame = { 0 }; // per-frame PCM buffer
			bool is_processing = true;

			while (is_processing)
			{
				std::fill(temp_frame.begin(), temp_frame.end(), 0);
				int ret = speex_decode_int(m_decodeState, &m_decodeBits, temp_frame.data());
				switch (ret)
				{
				case 0: // full frame decoded
					linear_pcm_audio.insert(linear_pcm_audio.end(), temp_frame.begin(), temp_frame.end());
					break;
				case -1: // no more complete frames — exit loop
					is_processing = false;
					break;
				case -2:  // decoder error, output a silence frame, then stop
					is_processing = false;
					std::fill(temp_frame.begin(), temp_frame.end(), 0);
					linear_pcm_audio.insert(linear_pcm_audio.end(), temp_frame.begin(), temp_frame.end());
					break;
				}
			}
		}

		uint8_t SpeexTranscoder::get_payload_type()
		{
			return PT_SPEEX_NB;
		}

		int SpeexTranscoder::get_bitrate()
		{
			return BIT_SPEEX_NB;
		}

		int SpeexTranscoder::get_sampling_rate()
		{
			constexpr int SPEEX_NB_SAMPLING_RATE = 8000;
			return SPEEX_NB_SAMPLING_RATE;
		}

		void SpeexTranscoder::initialize()
		{
			m_encodeState = speex_encoder_init(&speex_nb_mode);
			if (!m_encodeState)
			{
				LOG_FATAL("Failed to initialize Speex encoder");
				throw std::bad_alloc();
			}

			m_decodeState = speex_decoder_init(&speex_nb_mode);
			if (!m_decodeState)
			{
				LOG_FATAL("Failed to initialize Speex decoder");
				throw std::bad_alloc();
			}

			speex_bits_init(&m_encodeBits);
			speex_bits_init(&m_decodeBits);
		}

		void SpeexTranscoder::cleanup()
		{
			if (m_encodeState)
			{
				speex_encoder_destroy(m_encodeState);
				m_encodeState = nullptr;
			}

			if (m_decodeState)
			{
				speex_decoder_destroy(m_decodeState);
				m_decodeState = nullptr;
			}

			speex_bits_destroy(&m_encodeBits);
			speex_bits_destroy(&m_decodeBits);
		}

		void SpeexTranscoder::copy_speex_bits(SpeexBits& bits, const SpeexBits& other_bits)
		{
			bits = other_bits;
			std::unique_ptr<char[]> SpeexBits_chars_ptr = std::make_unique<char[]>(other_bits.buf_size); 
			std::copy(other_bits.chars, other_bits.chars + other_bits.buf_size, SpeexBits_chars_ptr.get());
			bits.chars = SpeexBits_chars_ptr.release();
		}
	}
}



