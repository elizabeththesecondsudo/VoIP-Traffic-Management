#ifndef ENDPOINTS_H
#define ENDPOINTS_H
#include <iostream>
#include <boost/asio.hpp>
#include "RulesConfig.h"

namespace VTM
{
	namespace AudioRelay
	{
        using namespace boost::asio::ip;

        struct Endpoints
        {
            udp::endpoint rtp;
            int listening_rtp;
            udp::endpoint rtcp;
            int listening_rtcp;

            Endpoints() = default;
            Endpoints(const RulesManager::SourceConfig& cfg)
                :rtp(make_address(cfg.ip), cfg.rtp_port),
                listening_rtp(cfg.expected_rtp_port),
                rtcp(make_address(cfg.ip), cfg.rtcp_port),
                listening_rtcp(cfg.expected_rtcp_port) {
            }
        };

        struct SessionEndpoints
        {
            Endpoints A, B;

            SessionEndpoints(const std::pair<RulesManager::SourceConfig, RulesManager::SourceConfig>& cfg)
                :A(cfg.first), B(cfg.second) {
            }
        };

        struct UdpEndpointHash
        {
            size_t operator()(const udp::endpoint& ep) const noexcept
            {
                return std::hash<std::string>()(ep.address().to_string()) ^ std::hash<uint16_t>()(ep.port());
            }
        };

        struct UdpEndpointEqual
        {
            bool operator()(const udp::endpoint& lhs, const udp::endpoint& rhs) const noexcept
            {
                return lhs.address() == rhs.address() && lhs.port() == rhs.port();
            }
        };

	}
}

#endif // !ENDPOINTS_H
