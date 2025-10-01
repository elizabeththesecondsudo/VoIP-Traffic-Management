#ifndef PACKET_PROTOCOL_H
#define PACKET_PROTOCOL_H

#include <string_view>
#include <string>

namespace VTM
{
    namespace AudioRelay
    {
        enum class PacketProtocol
        {
            Rtp,
            Rtcp,
            WebSocket
        };

        struct ProtocolInfo
        {
            PacketProtocol type;
            std::string_view name;
        };

        const ProtocolInfo& ProtocolInfoByType(PacketProtocol type);
        const ProtocolInfo& ProtocolInfoByName(std::string_view name);
    }
}

#endif // PACKET_PROTOCOL_H
