#ifndef ENDPOINTS_H
#define ENDPOINTS_H

#include <iostream>
#include <boost/asio.hpp>
#include "RulesConfig.h"

namespace VTM
{
	namespace AudioRelay
	{
        struct SessionEndpoints
        {
            struct Endpoints
            {
                boost::asio::ip::udp::endpoint rtp;
                boost::asio::ip::udp::endpoint rtcp;

                Endpoints() = default;
                Endpoints(const Config::RulesManager::SourceConfig& config)
                    :rtp(boost::asio::ip::make_address(config.ip), config.rtp_port),
                    rtcp(boost::asio::ip::make_address(config.ip), config.rtcp_port)
                {

                }
            };

            Endpoints A, B;

            SessionEndpoints(const std::pair<Config::RulesManager::SourceConfig, Config::RulesManager::SourceConfig>& config_pair)
                :A(config_pair.first), B(config_pair.second) 
            {

            }
        };

        struct UdpEndpointHash
        {
            size_t operator()(const boost::asio::ip::udp::endpoint& endpoint) const noexcept
            {
                return std::hash<std::string>()(endpoint.address().to_string()) ^ std::hash<uint16_t>()(endpoint.port());
            }
        };

        struct UdpEndpointEqual
        {
            bool operator()(const boost::asio::ip::udp::endpoint& lhs, const boost::asio::ip::udp::endpoint& rhs) const noexcept
            {
                return lhs.address() == rhs.address() && lhs.port() == rhs.port();
            }
        };

	}
}

#endif // !ENDPOINTS_H
