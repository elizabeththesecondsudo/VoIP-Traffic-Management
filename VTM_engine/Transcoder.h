#ifndef TRANSCODER_H
#define TRANSCODER_H
#include <vector>

namespace VTM
{
    namespace AudioTranscoding
    {
        template<typename Codec_transcoder>
        class Transcoder
        {
        public:
            enum PayloadType :uint8_t 
            {
                PT_G711_ALAW = 8, 
                PT_SPEEX_NB = 97
            };
            enum Bitrate :int 
            {
                BIT_G711_ALAW = 64000,
                BIT_SPEEX_NB = 15000
            };

            void compress(std::vector<uint8_t>& encoded_audio, const std::vector<int16_t>& linear_pcm_audio)
            {
                static_cast<Codec_transcoder*>(this)->compress(encoded_audio, linear_pcm_audio);
            }

            void decompress(const std::vector<uint8_t>& encoded_audio, std::vector<int16_t>& linear_pcm_audio)
            {
                static_cast<Codec_transcoder*>(this)->decompress(encoded_audio, linear_pcm_audio);
            }

            static uint8_t get_payload_type() 
            {
                return Codec_transcoder::get_payload_type();
            }

            static int get_bitrate() 
            {
                return Codec_transcoder::get_bitrate();
            }

            static int get_sampling_rate() 
            {
                return Codec_transcoder::get_sampling_rate();
            }

        protected:
            Transcoder() = default; 
            ~Transcoder() = default;
        };
    }
}


#endif // !TRANSCODER_H
