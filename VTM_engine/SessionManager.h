#ifndef SESSION_MANAGER_H
#define SESSION_MANAGER_H

#include <unordered_map>
#include <memory>
#include "AudioSession.h"
#include "Endpoints.h"
#include <boost/uuid/uuid.hpp>
#include <boost/uuid/random_generator.hpp>
#include <boost/uuid/uuid_io.hpp>
#include "PacketProtocol.h"
#include <boost/asio/awaitable.hpp>
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/detached.hpp>
#include <boost/asio/use_awaitable.hpp>

namespace VTM
{
    namespace AudioRelay
    {
        class SessionManager
        {
        public:
            SessionManager(boost::asio::io_context& io_context);
            ~SessionManager() noexcept;
            bool ensure_session(const boost::asio::ip::udp::endpoint& endpoint, PacketProtocol protocol);
            void dispatch_packet_to_session(const boost::asio::ip::udp::endpoint& endpoint, std::shared_ptr<std::vector<uint8_t>> packet, PacketProtocol protocol) const;

        private:
            void remove_inactive_sessions();
            boost::asio::awaitable<void> cleanup_loop();
            void create_session(const std::pair<Config::RulesManager::SourceConfig, Config::RulesManager::SourceConfig>& config);

            std::unordered_map<boost::asio::ip::udp::endpoint, std::shared_ptr<AudioSession>, UdpEndpointHash, UdpEndpointEqual> endpoint_to_session_;
            boost::asio::io_context& io_context_;
            boost::uuids::random_generator uuid_gen_;
            boost::asio::steady_timer cleanup_timer_;
        };
    }
}

#endif // !SESSION_MANAGER_H
