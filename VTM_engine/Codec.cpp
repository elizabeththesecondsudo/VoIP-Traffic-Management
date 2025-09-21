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

            inline std::string normalize_codec_name(std::string_view name)
            {
                std::string lowered(name);
                std::transform(lowered.begin(), lowered.end(), lowered.begin(), ::tolower);

                if (!lowered.empty())
                {
                    lowered[0] = static_cast<char>(::toupper(lowered[0]));
                }

                return lowered;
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

        const CodecInfo& codec_info(std::string_view name)
        {
            std::string normalized = normalize_codec_name(name);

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

        bool is_supported_codec_name(std::string_view name)
        {
            std::string normalized = normalize_codec_name(name);

            for (const auto& info : kCodecTable)
            {
                if (info.name == normalized)
                {
                    return true;
                }
            }
            return false;
        }
    }
}
