#ifndef PACKET_PROTOCOL_H
#define PACKET_PROTOCOL_H

#include <string_view>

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

        std::string_view protocol_name(PacketProtocol protocol);
    }
}

#endif // !PACKET_PROTOCOL_H
