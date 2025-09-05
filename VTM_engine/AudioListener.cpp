#include "AudioListener.h"
#include "Logger.h"
#include "Typedefs.h"

namespace VTM 
{
    namespace AudioRelay 
    {
        AudioListener::AudioListener(net::io_context& io_context, SocketRegistry& socket_registry)
            : io_context_(io_context), socket_registry_(socket_registry), session_manager_(io_context),
            max_receive_size_(RulesManager::get_instance().find_biggest_mtu())
        {
            LOG_INFO("Initializing VoIP Traffic Management...");

            start_receives(PacketProtocol::RTP);
            start_receives(PacketProtocol::RTCP);
        }

        void AudioListener::rebuild_receivers()
        {
            LOG_INFO("Rebuilding AudioListener receivers...");

            const size_t new_mtu = RulesManager::get_instance().find_biggest_mtu();

            if (new_mtu != max_receive_size_) 
            {
                LOG_INFO("Max receive size (MTU) updated from " + std::to_string(max_receive_size_) + " to " + std::to_string(new_mtu));
                max_receive_size_ = new_mtu;
            }
            else LOG_DEBUG("Max receive size (MTU) unchanged at " + std::to_string(max_receive_size_));

            start_receives(PacketProtocol::RTP);
            start_receives(PacketProtocol::RTCP);
        }

        void AudioListener::start_receives(PacketProtocol protocol)
        {
            auto socket = socket_registry_.get_socket(protocol);

            if (!socket) 
            {
                LOG_ERROR("No socket available for protocol " + std::string(protocol_name(protocol)));
                return;
            }

            receive_loop(protocol, socket);
        }

        void AudioListener::receive_loop(PacketProtocol protocol, std::shared_ptr<udp::socket> socket)
        {
            auto buffer = std::make_shared<std::vector<uint8_t>>(max_receive_size_);

            udp::endpoint& remote_endpoint_ref = (protocol == PacketProtocol::RTP) ? rtp_remote_endpoint_
                : rtcp_remote_endpoint_;

            socket->async_receive_from(net::buffer(*buffer), remote_endpoint_ref,
                [=](const boost::system::error_code& error, size_t bytes_transferred)
                {
                    receive_loop(protocol, socket);

                    if (error)
                    {
                        LOG_ERROR(std::string(protocol_name(protocol)) + " receive error: " + error.message());
                        return;
                    }

                    buffer->resize(bytes_transferred);

                    const auto& endpoint = (protocol == PacketProtocol::RTP) ? rtp_remote_endpoint_
                        : rtcp_remote_endpoint_;

                    LOG_DEBUG("Received " + std::string(protocol_name(protocol)) + " packet of " +
                        std::to_string(bytes_transferred) + " bytes from " +
                        endpoint.address().to_string() + ":" + std::to_string(endpoint.port()));

                    if (session_manager_.ensure_session(endpoint, protocol))
                    {
                        session_manager_.dispatch_packet_to_session(endpoint, buffer, protocol);
                    }
                    else 
                    {
                        LOG_WARNING(std::string(protocol_name(protocol)) + " packet from unknown source: " +
                            endpoint.address().to_string() + ":" + std::to_string(endpoint.port()));
                    }
                });
        }
    }
}
