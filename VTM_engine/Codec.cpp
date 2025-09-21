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

        const CodecInfo& codec_info(std::string_view name)
        {
            std::string normalized(name);
            std::transform(normalized.begin(), normalized.end(), normalized.begin(), ::tolower);
            normalized[0] = static_cast<char>(::toupper(normalized[0]));

            for (const auto& info : kCodecTable)
            {
                if (info.name == normalized)
                {
                    return info;
                }
            }

            throw std::invalid_argument(std::format("Unknown codec: {}", name));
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
