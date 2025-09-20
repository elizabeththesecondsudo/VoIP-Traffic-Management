#include "Codec.h"
#include <stdexcept>
#include <format>
#include <algorithm>

namespace VTM
{
    namespace AudioTranscoding
    {
        std::string_view codec_name(PayloadType pt)
        {
            switch (pt)
            {
            case PayloadType::Ulaw: return "Ulaw"; 
            case PayloadType::Alaw: return "Alaw"; 
            case PayloadType::Speex: return "Speex"; 
            case PayloadType::Opus:  return "Opus"; 
            default: throw std::invalid_argument(std::format("Unknown payload type: {}", static_cast<int>(pt)));
            }
        }

        PayloadType codec_from_string(const std::string& name)
        {
            std::string lowered = name;
            std::transform(lowered.begin(), lowered.end(), lowered.begin(), ::tolower);

            if (lowered == "ulaw") return PayloadType::Ulaw;
            if (lowered == "alaw") return PayloadType::Alaw;
            if (lowered == "speex") return PayloadType::Speex;
            if (lowered == "opus") return PayloadType::Opus;
            throw std::invalid_argument(std::format("Unknown codec: {}", name));
        }

        int codec_bitrate(PayloadType pt)
        {
            switch (pt)
            {
            case PayloadType::Ulaw: return 64000;
            case PayloadType::Alaw: return 64000;
            case PayloadType::Speex: return 15000;
            case PayloadType::Opus: return 16000;
            default: return 0;
            }
        }

        bool is_supported_payload_type(uint8_t pt)
        {
            switch (static_cast<PayloadType>(pt)) 
            {
            case PayloadType::Ulaw:
            case PayloadType::Alaw:
            case PayloadType::Speex:
            case PayloadType::Opus:
                return true;
            default:
                return false;
            }
        }
    }
}