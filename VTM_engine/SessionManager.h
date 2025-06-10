#ifndef SESSION_MANAGER_H
#define SESSION_MANAGER_H
#include <unordered_map>
#include <memory>
#include "AudioSession.h"
#include "Endpoints.h"
#include <boost/uuid/uuid.hpp>
#include <boost/uuid/random_generator.hpp>
#include <boost/uuid/uuid_io.hpp>


namespace VTM
{
    namespace AudioRelay
    {
        class SessionManager
        {
        public:
            using SessionMap = std::unordered_map<udp::endpoint, std::shared_ptr<AudioSession>, UdpEndpointHash, UdpEndpointEqual>;
            using SourceConfigPair = std::pair<RulesManager::SourceConfig, RulesManager::SourceConfig>;

            SessionManager(boost::asio::io_context&);
            ~SessionManager();
            bool is_exist(const udp::endpoint&, bool);
            void route_rtp_packet(const udp::endpoint&, std::shared_ptr<std::vector<uint8_t>>);
            void route_rtcp_packet(const udp::endpoint&, std::shared_ptr<std::vector<uint8_t>>);

        private:
            void cleanup_inactive_sessions();
            void schedule_next_cleanup();
            void create_session(const SourceConfigPair&);

            SessionMap m_sessions;
            boost::asio::io_context& m_ioContext;
            boost::uuids::random_generator gen;
            boost::asio::steady_timer m_cleanupTimer;
        };
    }
}

#endif // !SESSION_MANAGER_H
