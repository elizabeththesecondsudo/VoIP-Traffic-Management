#include "SocketRegistry.h"
#include "Logger.h"
#include "Typedefs.h"

namespace VTM 
{
    namespace AudioRelay 
    {

        SocketRegistry::SocketRegistry(net::io_context& io_context) noexcept :io_context_(io_context) {}

        std::expected<std::shared_ptr<udp::socket>, std::string> SocketRegistry::make_bound_socket(net::io_context& io_context, uint16_t port)
        {
            boost::system::error_code error;
            auto socket = std::make_shared<udp::socket>(io_context);

            socket->open(udp::v4(), error);
            if (error) return std::unexpected(std::format("open: {}", error.message()));

            socket->set_option(net::socket_base::reuse_address(true), error);
            if (error) return std::unexpected(std::format("set_option: {}", error.message()));

            socket->bind(udp::endpoint(udp::v4(), port), error);
            if (error) return std::unexpected(std::format("bind: {}", error.message()));

            return socket;
        }

        void SocketRegistry::build_from_rules()
        {
            auto& rules = Config::RulesManager::instance();

            bind_socket(PacketProtocol::RTP, rtp_socket_, rtp_port_);
            bind_socket(PacketProtocol::RTCP, rtcp_socket_, rtcp_port_);
        }

        void SocketRegistry::bind_socket(PacketProtocol protocol, std::shared_ptr<udp::socket>& socket, uint16_t& current_port)
        {
            auto& rules = Config::RulesManager::instance();
            uint16_t want_port = rules.port(protocol);

            if (!socket || current_port != want_port)
            {
                auto result = make_bound_socket(io_context_, want_port);
                if (result)
                {
                    socket.swap(*result);
                    current_port = want_port;
                    LOG_INFO(std::format("{} socket bound to port: {}", protocol_info(protocol).name, want_port));
                }
                else
                {
                    if (!socket)
                    {
                        LOG_FATAL(std::format("Critical: Failed to bind {} socket ({})", protocol_info(protocol).name, result.error()));
                        throw std::runtime_error( std::format("Critical: Failed to bind {} socket ({})", protocol_info(protocol).name, result.error()));
                    }
                    else
                    {
                        LOG_ERROR(std::format(
                            "Failed to bind new {} socket ({}), keeping old one on port {}",
                            protocol_info(protocol).name, result.error(), current_port));
                    }
                }
            }
        }

        std::shared_ptr<udp::socket> SocketRegistry::socket(PacketProtocol protocol) const
        {
            switch (protocol)
            {
            case PacketProtocol::RTP: return rtp_socket_;
            case PacketProtocol::RTCP: return rtcp_socket_;
            default: return nullptr;
            }
        }

        uint16_t SocketRegistry::bound_port(PacketProtocol protocol) const
        {
            switch (protocol)
            {
            case PacketProtocol::RTP: return rtp_port_;
            case PacketProtocol::RTCP: return rtcp_port_;
            }

            return {};
        }
    }
} 
