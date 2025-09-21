#include <boost/asio/co_spawn.hpp>
#include <boost/asio/detached.hpp>
#include <boost/asio/use_awaitable.hpp>
#include "AudioListener.h"
#include "Logger.h"
#include "Typedefs.h"
#include "RulesConfig.h"

namespace VTM
{
    namespace AudioRelay
    {
        AudioListener::AudioListener(net::io_context& io_context, SocketRegistry& socket_registry)
            : io_context_(io_context),
            socket_registry_(socket_registry),
            session_manager_(io_context),
            max_receive_size_(Config::RulesManager::instance().find_biggest_mtu()),
            rtp_recv_buffer_(max_receive_size_, 0),
            rtcp_recv_buffer_(max_receive_size_, 0)
        {
            LOG_INFO("Initializing VoIP Traffic Management...");

            net::co_spawn(io_context_, receive_loop(PacketProtocol::RTP, rtp_recv_buffer_), net::detached);
            net::co_spawn(io_context_, receive_loop(PacketProtocol::RTCP, rtcp_recv_buffer_), net::detached);
        }

        void AudioListener::rebuild_receivers()
        {
            LOG_INFO("Rebuilding AudioListener receivers...");

            const size_t new_mtu = Config::RulesManager::instance().find_biggest_mtu();

            if (new_mtu != max_receive_size_)
            {
                LOG_INFO(std::format("Max receive size (MTU) updated from {} to {}", max_receive_size_, new_mtu));
                max_receive_size_ = new_mtu;       
                rtp_recv_buffer_.resize(new_mtu, 0);
                rtcp_recv_buffer_.resize(new_mtu, 0);
            }
            else
            {
                LOG_DEBUG(std::format("Max receive size (MTU) unchanged at {}", max_receive_size_));
            }

            net::co_spawn(io_context_, receive_loop(PacketProtocol::RTP, rtp_recv_buffer_), net::detached);
            net::co_spawn(io_context_, receive_loop(PacketProtocol::RTCP, rtcp_recv_buffer_), net::detached);
        }

        net::awaitable<void> AudioListener::receive_loop(PacketProtocol protocol, std::vector<uint8_t>& recv_buffer)
        {
            auto socket = socket_registry_.socket(protocol);
            if (!socket)
            {
                LOG_ERROR(std::format("No socket available for protocol {}", protocol_info(protocol).name));
                co_return;
            }

            udp::endpoint remote_endpoint;

            while (true)
            {
                boost::system::error_code error;
                size_t bytes_transferred = co_await socket->async_receive_from(
                    net::buffer(recv_buffer),
                    remote_endpoint,
                    net::redirect_error(net::use_awaitable, error));

                if (error)
                {
                    LOG_ERROR(std::format("{} receive error: {}", protocol_info(protocol).name, error.message()));
                    continue; 
                }

                auto buffer = std::make_shared<std::vector<uint8_t>>(
                    recv_buffer.begin(),
                    recv_buffer.begin() + bytes_transferred);

                LOG_DEBUG(std::format("Received {} packet of {} bytes from {}:{}",
                    protocol_info(protocol).name,
                    bytes_transferred,
                    remote_endpoint.address().to_string(),
                    remote_endpoint.port()));

                if (session_manager_.ensure_session(remote_endpoint, protocol))
                {
                    session_manager_.dispatch_packet_to_session(remote_endpoint, buffer, protocol);
                }
                else
                {
                    LOG_WARNING(std::format("{} packet from unknown source: {}:{}",
                        protocol_info(protocol).name,
                        remote_endpoint.address().to_string(),
                        remote_endpoint.port()));
                }
            }
        }
    }
}
