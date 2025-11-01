#ifndef SOCKET_REGISTRY_H
#define SOCKET_REGISTRY_H

#include <memory>
#include <boost/asio.hpp>
#include <expected>
#include "PacketProtocol.h"
#include "RulesConfig.h"
#include "SystemErrors.h"

namespace VTM
{
    namespace AudioRelay
    {
        class SocketRegistry
        {
        public:
            // === Lifecycle ===
            SocketRegistry(boost::asio::io_context& io_context) noexcept;
            ~SocketRegistry() noexcept = default;

        public:
            // === Public API ===
            void BuildFromRules();
            std::shared_ptr<boost::asio::ip::udp::socket> GetSocket(PacketProtocol protocol) const noexcept;
            uint16_t BoundPort(PacketProtocol protocol) const noexcept;

        private:
            // === Internal Helpers ===
            std::expected<std::shared_ptr<boost::asio::ip::udp::socket>, SocketError> MakeBoundSocket(boost::asio::io_context& io_context, PacketProtocol protocol, uint16_t port);
            std::expected<std::shared_ptr<boost::asio::ip::udp::socket>, SocketError> OpenSocket(boost::asio::io_context& io_context, PacketProtocol protocol);
            std::expected<std::shared_ptr<boost::asio::ip::udp::socket>, SocketError> SetReuseOption(std::shared_ptr<boost::asio::ip::udp::socket> socket, PacketProtocol protocol);
            std::expected<std::shared_ptr<boost::asio::ip::udp::socket>, SocketError> BindSocket(std::shared_ptr<boost::asio::ip::udp::socket> socket, PacketProtocol protocol, uint16_t port);
            void BindSocketInstance(PacketProtocol protocol, std::shared_ptr<boost::asio::ip::udp::socket>& socket, uint16_t& current_port);

        private:
            // === Internal State ===
            boost::asio::io_context& io_context_;
            std::shared_ptr<boost::asio::ip::udp::socket> rtp_socket_;
            std::shared_ptr<boost::asio::ip::udp::socket> rtcp_socket_;
            uint16_t rtp_port_ = 0;
            uint16_t rtcp_port_ = 0;
        };
    }
}

#endif // SOCKET_REGISTRY_H
