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

        void AudioSender::send_packet(PacketProtocol protocol, std::shared_ptr<std::vector<uint8_t>> packet, const udp::endpoint& destination_endpoint)
        {
            auto socket = socket_registry_.socket(protocol);
            if (!socket) 
            {
                LOG_WARNING(std::format("{} socket is not available", protocol_info(protocol).name));
                return;
            }

            socket->async_send_to(net::buffer(*packet), destination_endpoint,
                [=](const boost::system::error_code& error, size_t bytes_sent) 
                {
                    if (error)
                    {
                        LOG_ERROR(std::format("{} send error: {}", protocol_info(protocol).name, error.message()));
                    }
                    else 
                    {
                        LOG_DEBUG(std::format("Sent {} packet of {} bytes to {}:{}",
                            protocol_info(protocol).name,
                            bytes_sent,
                            destination_endpoint.address().to_string(),
                            destination_endpoint.port()));
                    }
                });
        }
    }
} 
