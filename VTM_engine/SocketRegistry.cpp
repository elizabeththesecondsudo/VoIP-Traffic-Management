#include "SocketRegistry.h"
#include "Logger.h"
#include "Typedefs.h"

namespace VTM 
{
    namespace AudioRelay 
    {

        SocketRegistry::SocketRegistry(net::io_context& io_context) noexcept :io_context_(io_context) {}

        std::shared_ptr<udp::socket> SocketRegistry::make_bound_socket(net::io_context& io_context, uint16_t port)
        {
            auto socket = std::make_shared<udp::socket>(io_context);
            socket->open(udp::v4());
            socket->set_option(net::socket_base::reuse_address(true));
            socket->bind(udp::endpoint(udp::v4(), port));
            return socket;
        }

        void SocketRegistry::build_from_rules()
        {
            auto& rules = RulesManager::get_instance();

            const uint16_t want_rtp = rules.get_port(PacketProtocol::RTP);
            const uint16_t want_rtcp = rules.get_port(PacketProtocol::RTCP);

            if (!rtp_socket_ || rtp_port_ != want_rtp)
            {
                rtp_socket_ = make_bound_socket(io_context_, want_rtp);
                rtp_port_ = want_rtp;
                LOG_INFO("RTP socket created/bound on port: " + std::to_string(want_rtp));
            }

            if (!rtcp_socket_ || rtcp_port_ != want_rtcp) 
            {
                rtcp_socket_ = make_bound_socket(io_context_, want_rtcp);
                rtcp_port_ = want_rtcp;
                LOG_INFO("RTCP socket created/bound on port: " + std::to_string(want_rtcp));
            }
        }

        std::shared_ptr<udp::socket> SocketRegistry::get_socket(PacketProtocol protocol) const
        {
            switch (protocol)
            {
            case PacketProtocol::RTP: return rtp_socket_;
            case PacketProtocol::RTCP: return rtcp_socket_;
            }

            return nullptr;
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
