#ifndef SPEEX_TRANSCODER_H
#define SPEEX_TRANSCODER_H
#include <speex/speex.h>
#include "Transcoder.h"
#include <array>

namespace VTM
{
	namespace AudioTranscoding
	{
		class SpeexTranscoder :public Transcoder<SpeexTranscoder>
		{
		public:
			static constexpr size_t kFrameSize = 160; // 20ms 8kHz per channel

			SpeexTranscoder();
			~SpeexTranscoder() noexcept;
			SpeexTranscoder(const SpeexTranscoder& other) = delete;
			SpeexTranscoder& operator=(const SpeexTranscoder& other) = delete;
			SpeexTranscoder(SpeexTranscoder&& other) noexcept;
			SpeexTranscoder& operator=(SpeexTranscoder&& other) noexcept;

			void encode(std::vector<uint8_t>& encoded_audio, std::span<const int16_t> linear_pcm_audio);
			void decode(std::span<const uint8_t> encoded_audio, std::vector<int16_t>& linear_pcm_audio);

			static uint8_t payload_type();
			static int bitrate();
			static int sampling_rate();
			static std::string_view name();

		private:
			void initialize();
			void cleanup() noexcept;

			void* encoder_state_ = nullptr;
			void* decoder_state_ = nullptr;
			SpeexBits encoder_bits_;
			SpeexBits decoder_bits_;
		};
	}
}

#endif // !SPEEX_TRANSCODER_H