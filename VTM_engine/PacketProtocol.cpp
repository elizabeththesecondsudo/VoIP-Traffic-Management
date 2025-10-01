#include "PacketProtocol.h"
#include <format>
#include <array>
#include <algorithm>
#include <stdexcept>

namespace VTM
{
    namespace AudioRelay
    {
        namespace
        {
            constexpr inline size_t kSupportedProtocolCount = 3;
            constexpr inline std::array<ProtocolInfo, kSupportedProtocolCount> kProtocolTable = { {
                { PacketProtocol::Rtp, "RTP" },
                { PacketProtocol::Rtcp, "RTCP" },
                { PacketProtocol::WebSocket, "WEBSOCKET" }
            } };

            inline std::string normalize_codec_name(std::string_view name)
            {
                std::string uppercase_name(name);
                std::transform(uppercase_name.begin(), uppercase_name.end(), uppercase_name.begin(), ::toupper);

                return uppercase_name;
            }
        }

        const ProtocolInfo& ProtocolInfoByType(PacketProtocol type)
        {
            for (const auto& protocol : kProtocolTable)
            {
                if (type == protocol.type)
                {
                    return protocol;
                }
            }

            throw std::invalid_argument(std::format("Unknown protocol: {}", static_cast<int>(type)));
        }

        const ProtocolInfo& ProtocolInfoByName(std::string_view name)
        {
            std::string normalized = normalize_codec_name(name);

            for (const auto& protocol : kProtocolTable)
            {
                if (normalized == protocol.name)
                {
                    return protocol;
                }
            }

            throw std::invalid_argument(std::format("Unknown protocol: {}", normalized));
        }
    }
}
