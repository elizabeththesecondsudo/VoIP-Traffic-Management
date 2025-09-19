#ifndef SOCKET_REGISTRY_H
#define SOCKET_REGISTRY_H

#include <memory>
#include <boost/asio.hpp>
#include "PacketProtocol.h"
#include "RulesConfig.h"
#include <expected>

namespace VTM 
{
    namespace AudioRelay 
    {
        class SocketRegistry 
        {
        public:
            SocketRegistry(boost::asio::io_context& io_context) noexcept;
            ~SocketRegistry() noexcept = default;
            void build_from_rules();
            std::shared_ptr<boost::asio::ip::udp::socket> socket(PacketProtocol protocol) const;
            uint16_t bound_port(PacketProtocol protocol) const;

        private:
            std::expected<std::shared_ptr<boost::asio::ip::udp::socket>, std::string> make_bound_socket(boost::asio::io_context& io_context, uint16_t port);
            void bind_socket(PacketProtocol protocol, std::shared_ptr<boost::asio::ip::udp::socket>& socket, uint16_t& current_port);

            boost::asio::io_context& io_context_;
            std::shared_ptr<boost::asio::ip::udp::socket> rtp_socket_;
            std::shared_ptr<boost::asio::ip::udp::socket> rtcp_socket_;
            uint16_t rtp_port_ = 0;
            uint16_t rtcp_port_ = 0;
        };
    }
}

#endif // !SOCKET_REGISTRY_H
