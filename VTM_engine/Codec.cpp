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
                { PayloadType::Ulaw,  "ULAW",  64000, kSampleRate },
                { PayloadType::Alaw,  "ALAW",  64000, kSampleRate },
                { PayloadType::Speex, "SPEEX", 15000, kSampleRate },
                { PayloadType::Opus,  "OPUS",  16000, kSampleRate }
            } };

            inline std::string NormalizeCodecName(std::string_view name)
            {
                std::string uppercase_name(name);
                std::transform(uppercase_name.begin(), uppercase_name.end(), uppercase_name.begin(), ::toupper);

                return uppercase_name;
            }
        }

        const CodecInfo& CodecInfoByType(PayloadType pt)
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

        const CodecInfo& CodecInfoByName(std::string_view name)
        {
            std::string normalized = NormalizeCodecName(name);

            for (const auto& info : kCodecTable)
            {
                if (info.name == normalized)
                {
                    return info;
                }
            }

            throw std::invalid_argument(std::format("Unknown codec: {}", name));
        }

        bool IsSupportedPayloadType(uint8_t pt)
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

        bool IsSupportedCodecName(std::string_view name)
        {
            std::string normalized = NormalizeCodecName(name);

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
