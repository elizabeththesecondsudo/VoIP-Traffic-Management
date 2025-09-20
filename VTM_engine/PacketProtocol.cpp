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
            constexpr size_t kSupportedProtocolCount = 3;
            constexpr std::array<ProtocolInfo, kSupportedProtocolCount> kProtocolTable = { {
                { PacketProtocol::RTP, "rtp" },
                { PacketProtocol::RTCP, "rtcp" },
                { PacketProtocol::WebSocket, "websocket" }
            } };
        }

        const ProtocolInfo& protocol_info(PacketProtocol type)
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

        const ProtocolInfo& protocol_info(const std::string& name)
        {
            std::string lowered = name;
            std::transform(lowered.begin(), lowered.end(), lowered.begin(), ::tolower);

            for (const auto& protocol : kProtocolTable)
            {
                if (lowered == protocol.name)
                {
                    return protocol;
                }
            }

            throw std::invalid_argument(std::format("Unknown protocol: {}", lowered));
        }
    }
}
