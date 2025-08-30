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

        inline std::string_view protocol_name(PacketProtocol protocol)  
        {
            switch (protocol)
            {
            case PacketProtocol::RTP: return "RTP"; break;
            case PacketProtocol::RTCP: return "RTCP"; break;
            case PacketProtocol::WebSocket: return "WebSocket"; break;
            default: return "Unknown"; break;
            }
        }
    }
}

#endif // !PACKET_PROTOCOL_H
