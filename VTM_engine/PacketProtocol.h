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
            RTP,
            RTCP,
            WebSocket
        };

        struct ProtocolInfo
        {
            PacketProtocol type;
            std::string_view name;
        };

        const ProtocolInfo& protocol_info(PacketProtocol type);
        const ProtocolInfo& protocol_info(const std::string& name);
    }
}

#endif // !PACKET_PROTOCOL_H
