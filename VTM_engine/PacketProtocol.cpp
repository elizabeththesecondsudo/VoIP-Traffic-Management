#include "PacketProtocol.h"
#include <format>

namespace VTM
{
    namespace AudioRelay
    {
        std::string_view protocol_name(PacketProtocol protocol)
        {
            switch (protocol)
            {
            case PacketProtocol::RTP: return "RTP";
            case PacketProtocol::RTCP: return "RTCP";
            case PacketProtocol::WebSocket: return "WebSocket";
            default: throw std::invalid_argument(std::format("Invalid protocol type: {}", static_cast<int>(protocol)));
            }
        }
    }
}
