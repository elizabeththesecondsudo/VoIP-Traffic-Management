#include "SessionManager.h"
#include "Logger.h"
#include <algorithm>
#include <array>
#include "Typedefs.h"

namespace VTM
{
    namespace AudioRelay
    {
        SessionManager::SessionManager(net::io_context& io_context)
            :io_context_(io_context), cleanup_timer_(io_context)
        {
            LOG_INFO("SessionManager initialized.");
            net::co_spawn(io_context_, cleanup_loop(), net::detached);
        }

        SessionManager::~SessionManager() noexcept
        {
            cleanup_timer_.cancel();
        }

        bool SessionManager::ensure_session(const udp::endpoint& endpoint, PacketProtocol protocol)
        {
            auto session_itr = endpoint_to_session_.find(endpoint);

            if (session_itr != endpoint_to_session_.end())
            {
                LOG_DEBUG(std::format("Session already exists for endpoint: {}:{}", endpoint.address().to_string(), endpoint.port()));
                return true;
            }

            auto session_config_opt = Config::RulesManager::instance().find_session_config(endpoint, protocol);

            if (session_config_opt)
            {
                const auto& session_config = *session_config_opt;
                create_session(session_config);
                return true;
            }
            else
            {
                LOG_WARNING(std::format("Invalid endpoint received: {}:{}", endpoint.address().to_string(), endpoint.port()));
                return false;
            }
        }

        void SessionManager::dispatch_packet_to_session(const udp::endpoint& endpoint, std::shared_ptr<std::vector<uint8_t>> packet, PacketProtocol protocol) const
        {
            const auto session_itr = endpoint_to_session_.find(endpoint);
            if (session_itr != endpoint_to_session_.end())
            {
                const auto& session = session_itr->second;
                LOG_DEBUG(std::format("Packet routed from: {}:{}", endpoint.address().to_string(), endpoint.port()));
                switch (protocol)
                {
                case PacketProtocol::RTP: session->process_rtp_stream(endpoint, std::move(packet)); break;
                case PacketProtocol::RTCP: session->process_rtcp_stream(endpoint, std::move(packet)); break;
                }
            }
        }

        void SessionManager::create_session(const SourceConfigPair& config)
        {
            static constexpr size_t kEndpointsPerSession = 4;
            const auto id = uuid_gen_();
            auto session = std::make_shared<AudioSession>(config, io_context_, id);
            LOG_INFO(std::format("Created new session with ID: {}", to_string(session->session_id())));

            const auto& endpoints = session->session_endpoints();  
            const std::array<udp::endpoint, kEndpointsPerSession> keys{ endpoints.A.rtp, endpoints.B.rtp, endpoints.A.rtcp, endpoints.B.rtcp };

            for (const auto& key : keys)
            {
                endpoint_to_session_.emplace(key, session);
            }
        }

        void SessionManager::remove_inactive_sessions()
        {
            std::erase_if(endpoint_to_session_, [&](auto& kv)
            {
                auto& session = kv.second;
                if (!session->is_active()) 
                {
                    const auto id = session->session_id();
                    LOG_INFO(std::format("Removing inactive session {} for endpoint {}:{}",
                        boost::uuids::to_string(id),
                        kv.first.address().to_string(),
                        kv.first.port()));

                    return true; // mark for erase
                }

                return false; // keep
            });
        }

        net::awaitable<void> SessionManager::cleanup_loop()
        {
            static constexpr std::chrono::seconds kCleanupPeriod{ 5 };

            while (true)
            {
                cleanup_timer_.expires_after(kCleanupPeriod);

                boost::system::error_code error;
                co_await cleanup_timer_.async_wait(net::redirect_error(net::use_awaitable, error));

                if (error == net::error::operation_aborted) co_return;

                if (error)
                {
                    LOG_ERROR(std::format("Session cleanup timer error: {}", error.message()));
                    continue; 
                }

                remove_inactive_sessions();
            }
        }
    }
}