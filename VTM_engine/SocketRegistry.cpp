#include "SocketRegistry.h"
#include "Logger.h"
#include "Typedefs.h"

namespace VTM 
{
    namespace AudioRelay 
    {

        SocketRegistry::SocketRegistry(net::io_context& io_context) noexcept :io_context_(io_context) 
        {

        }

        void SocketRegistry::BuildFromRules()
        {
            auto& rules = Config::RulesManager::Instance();

            BindSocketInstance(PacketProtocol::Rtp, rtp_socket_, rtp_port_);
            BindSocketInstance(PacketProtocol::Rtcp, rtcp_socket_, rtcp_port_);
        }

        std::shared_ptr<udp::socket> SocketRegistry::Socket(PacketProtocol protocol) const
        {
            switch (protocol)
            {
            case PacketProtocol::Rtp: return rtp_socket_;
            case PacketProtocol::Rtcp: return rtcp_socket_;
            default: return nullptr;
            }
        }

        uint16_t SocketRegistry::BoundPort(PacketProtocol protocol) const
        {
            switch (protocol)
            {
            case PacketProtocol::Rtp: return rtp_port_;
            case PacketProtocol::Rtcp: return rtcp_port_;
            }

            return {};
        }

        std::expected<std::shared_ptr<udp::socket>, SocketError> SocketRegistry::MakeBoundSocket(net::io_context& io_context, PacketProtocol protocol, uint16_t port)
        {
            return OpenSocket(io_context, protocol)
                .and_then([&](std::shared_ptr<udp::socket> socket) { return SetReuseOption(socket, protocol); })
                .and_then([&](std::shared_ptr<udp::socket> socket) { return BindSocket(socket, protocol, port); });
        }

        std::expected<std::shared_ptr<udp::socket>, SocketError> SocketRegistry::OpenSocket(net::io_context& io_context, PacketProtocol protocol)
        {
            boost::system::error_code ec;
            auto socket = std::make_shared<udp::socket>(io_context);

            socket->open(udp::v4(), ec);
            if (ec)
            {
                return std::unexpected(SocketError(ec, protocol));
            }

            return socket;
        }

        std::expected<std::shared_ptr<udp::socket>, SocketError> SocketRegistry::SetReuseOption(std::shared_ptr<udp::socket> socket, PacketProtocol protocol)
        {
            boost::system::error_code ec;
            socket->set_option(net::socket_base::reuse_address(true), ec);
            if (ec)
            {
                return std::unexpected(SocketError(ec, protocol));
            }

            return socket;
        }

        std::expected<std::shared_ptr<udp::socket>, SocketError> SocketRegistry::BindSocket(std::shared_ptr<udp::socket> socket, PacketProtocol protocol, uint16_t port)
        {
            boost::system::error_code ec;
            socket->bind(udp::endpoint(udp::v4(), port), ec);
            if (ec)
            {
                return std::unexpected(SocketError(ec, protocol));
            }

            return socket;
        }

        void SocketRegistry::BindSocketInstance(PacketProtocol protocol, std::shared_ptr<udp::socket>& socket, uint16_t& current_port)
        {
            auto& rules = Config::RulesManager::Instance();
            uint16_t want_port = rules.Port(protocol);

            if (!socket || current_port != want_port)
            {
                auto result = MakeBoundSocket(io_context_, protocol, want_port);
                if (result)
                {
                    socket.swap(*result);
                    current_port = want_port;
                    LOG_INFO(std::format("{} socket bound to port: {}", ProtocolInfoByType(protocol).name, want_port));
                }
                else
                {
                    if (!socket)
                    {
                        LOG_FATAL(std::format("Critical: {}", result.error().What()));
                        throw std::runtime_error(result.error().What());
                    }
                    else
                    {
                        LOG_ERROR(std::format("Recoverable: {}, keeping old one on port {}",
                            result.error().What(), current_port));
                    }
                }
            }
        }
    }
} 
