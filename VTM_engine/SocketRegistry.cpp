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

            socket->open(boost::asio::ip::udp::v4(), error);
            if (error) return std::unexpected("open: " + error.message());

            socket->set_option(boost::asio::socket_base::reuse_address(true), error);
            if (error) return std::unexpected("set_option: " + error.message());

            socket->bind(boost::asio::ip::udp::endpoint(boost::asio::ip::udp::v4(), port), error);
            if (error) return std::unexpected("bind: " + error.message());

            return socket;
        }

        void SocketRegistry::build_from_rules()
        {
            auto& rules = RulesManager::get_instance();
            uint16_t want_rtp = rules.get_port(PacketProtocol::RTP);
            uint16_t want_rtcp = rules.get_port(PacketProtocol::RTCP);

            if (!rtp_socket_ || rtp_port_ != want_rtp)
            {
                auto rtp_result = make_bound_socket(io_context_, want_rtp);
                if (rtp_result)
                {
                    rtp_socket_.swap(*rtp_result);
                    rtp_port_ = want_rtp;
                    LOG_INFO("RTP socket bound to port: " + std::to_string(want_rtp));
                }
                else
                {
                    if (!rtp_socket_) 
                    {
                        LOG_FATAL("Critical: Failed to bind RTP socket (" + rtp_result.error() + ")");
                        throw std::runtime_error("Critical: Failed to bind RTP socket (" + rtp_result.error() + ")");
                    }
                    else
                    {
                        LOG_ERROR("Failed to bind new RTP socket (" + rtp_result.error() +
                            "), keeping old one on port " + std::to_string(rtp_port_));
                    }
                }
            }

            if (!rtcp_socket_ || rtcp_port_ != want_rtcp)
            {
                auto rtcp_result = make_bound_socket(io_context_, want_rtcp);
                if (rtcp_result)
                {
                    rtcp_socket_.swap(*rtcp_result);
                    rtcp_port_ = want_rtcp;
                    LOG_INFO("RTCP socket bound to port: " + std::to_string(want_rtcp));
                }
                else
                {
                    if (!rtcp_socket_) 
                    {
                        LOG_FATAL("Critical: Failed to bind RTCP socket (" + rtcp_result.error() + ")");
                        throw std::runtime_error("Critical: Failed to bind RTCP socket (" + rtcp_result.error() + ")");
                    }
                    else 
                    {
                        LOG_ERROR("Failed to bind new RTCP socket (" + rtcp_result.error() +
                            "), keeping old one on port " + std::to_string(rtcp_port_));
                    }
                }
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
