#ifndef PACKET_PROTOCOL_H
#define PACKET_PROTOCOL_H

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

        inline std::string protocol_name(PacketProtocol protocol)  
        {
            switch (protocol)
            {
            case PacketProtocol::RTP:  return "RTP";
            case PacketProtocol::RTCP: return "RTCP";
            case PacketProtocol::WebSocket: return "WebSocket";
            }

            return {};
        }
    }
}

#endif // !PACKET_PROTOCOL_H
