#include "AudioSender.h"
#include "Logger.h"
#include "Typedefs.h"

namespace VTM 
{
    namespace AudioRelay 
    {
        AudioSender::AudioSender(SocketRegistry& socket_registry) noexcept : socket_registry_(socket_registry)
        {

        }

        void AudioSender::SendPacket(PacketProtocol protocol, std::shared_ptr<std::vector<uint8_t>> packet, const udp::endpoint& destination_endpoint)
        {
            auto socket = socket_registry_.Socket(protocol);
            if (!socket)
            {
                LOG_ERROR(std::format("[{}] No available socket", ProtocolInfoByType(protocol).name));
                return;
            }

            socket->async_send_to(net::buffer(*packet), destination_endpoint,
                [=](const boost::system::error_code& ec, size_t bytes_sent) 
                {
                    if (ec)
                    {
                        SocketError error(ec, protocol);
                        LOG_ERROR(error.What());
                    }
                    else 
                    {
                        LOG_DEBUG(std::format("Sent {} packet of {} bytes to {}:{}",
                            ProtocolInfoByType(protocol).name,
                            bytes_sent,
                            destination_endpoint.address().to_string(),
                            destination_endpoint.port()));
                    }
                });
        }
    }
} 
