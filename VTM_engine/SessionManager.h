#ifndef SESSION_MANAGER_H
#define SESSION_MANAGER_H

#include <unordered_map>
#include <memory>
#include <boost/uuid/random_generator.hpp>
#include <boost/asio/awaitable.hpp>
#include "AudioSession.h"
#include "Endpoints.h"
#include "PacketProtocol.h"

namespace VTM
{
    namespace AudioRelay
    {
        class SessionManager
        {
        public:
            // === Lifecycle ===
            SessionManager(boost::asio::io_context& io_context);
            ~SessionManager() noexcept;

        public:
            // === Public API ===
            bool EnsureSession(const boost::asio::ip::udp::endpoint& endpoint, PacketProtocol protocol);
            void DispatchPacketToSession(const boost::asio::ip::udp::endpoint& endpoint, std::shared_ptr<std::vector<uint8_t>> packet, PacketProtocol protocol) const;

        private:
            // === Internal Helpers ===
            void CreateSession(const std::pair<Config::RulesManager::SourceConfig, Config::RulesManager::SourceConfig>& config);
            void RemoveInactiveSessions();
            boost::asio::awaitable<void> CleanupLoop();

        private:
            // === Internal State ===
            std::unordered_map<boost::asio::ip::udp::endpoint, std::shared_ptr<AudioSession>, UdpEndpointHash, UdpEndpointEqual> endpoint_to_session_;
            boost::asio::io_context& io_context_;
            boost::uuids::random_generator uuid_gen_;
            boost::asio::steady_timer cleanup_timer_;
        };
    }
}

#endif // SESSION_MANAGER_H
