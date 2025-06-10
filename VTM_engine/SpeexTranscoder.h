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
			using SpeexEncode = void*;
			using SpeexDecode = void*;

			static constexpr size_t FRAME_SIZE = 160;

			SpeexTranscoder();
			~SpeexTranscoder();
			SpeexTranscoder(const SpeexTranscoder&);
			SpeexTranscoder(SpeexTranscoder&&) noexcept;
			SpeexTranscoder& operator=(const SpeexTranscoder&);
			SpeexTranscoder& operator=(SpeexTranscoder&&) noexcept;

			void compress(std::vector<uint8_t>&, const std::vector<int16_t>&);
			void decompress(const std::vector<uint8_t>&, std::vector<int16_t>&);

			static uint8_t get_payload_type();
			static int get_bitrate();
			static int get_sampling_rate();

		private:
			void initialize();
			void cleanup();
			void copy_speex_bits(SpeexBits&, const SpeexBits&);

			SpeexEncode m_encodeState = nullptr; 
			SpeexDecode m_decodeState = nullptr;
			SpeexBits m_encodeBits; 
			SpeexBits m_decodeBits;
		};
	}
}

#endif // !SPEEX_TRANSCODER_H
