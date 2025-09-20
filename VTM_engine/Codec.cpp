#include "Codec.h"
#include <array>
#include <algorithm>
#include <cctype>
#include <format>

namespace VTM
{
    namespace AudioTranscoding
    {
        namespace
        {
            constexpr size_t kSupportedCodecsCount = 4;
            constexpr std::array<CodecInfo, kSupportedCodecsCount> kCodecTable = { {
                { PayloadType::Ulaw,  "Ulaw",  64000, kSampleRate },
                { PayloadType::Alaw,  "Alaw",  64000, kSampleRate },
                { PayloadType::Speex, "Speex", 15000, kSampleRate },
                { PayloadType::Opus,  "Opus",  16000, kSampleRate }
            } };

            inline PayloadType codec_from_string(const std::string& name)
            {
                std::string lowered = name;
                std::transform(lowered.begin(), lowered.end(), lowered.begin(), ::tolower);

                if (lowered == "ulaw") return PayloadType::Ulaw;
                if (lowered == "alaw") return PayloadType::Alaw;
                if (lowered == "speex") return PayloadType::Speex;
                if (lowered == "opus") return PayloadType::Opus;
                throw std::invalid_argument(std::format("Unknown codec: {}", name));
            }
        }

        const CodecInfo& codec_info(PayloadType pt)
        {
            for (const auto& info : kCodecTable)
            {
                if (info.payload_type == pt)
                {
                    return info;
                }
            }

            throw std::invalid_argument(std::format("Unknown payload type: {}", static_cast<int>(pt)));
        }

        const CodecInfo& codec_info(const std::string& name)
        {
            auto payload_type = codec_from_string(name);
            const auto& info = codec_info(payload_type);
            return info;
        }

        bool is_supported_payload_type(uint8_t pt)
        {
            for (const auto& info : kCodecTable)
            {
                if (pt == static_cast<uint8_t>(info.payload_type))
                {
                    return true;
                }
            }

            return false;
        }
    }
}
