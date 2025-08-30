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
            auto socket = socket_registry_.get_socket(protocol);
            if (!socket) 
            {
                LOG_WARNING(std::string(protocol_name(protocol)) + " socket is not available");
                return;
            }

            socket->async_send_to(net::buffer(*packet), destination_endpoint,
                [=](const boost::system::error_code& error, size_t bytes_sent) 
                {
                    if (error)
                    {
                        LOG_ERROR(std::string(protocol_name(protocol)) + " send error: " + error.message());
                    }
                    else 
                    {
                        LOG_DEBUG("Sent " + std::string(protocol_name(protocol)) + " packet of " +
                            std::to_string(bytes_sent) + " bytes to " +
                            destination_endpoint.address().to_string() + ":" + std::to_string(destination_endpoint.port()));
                    }
                });
        }
    }
} 
