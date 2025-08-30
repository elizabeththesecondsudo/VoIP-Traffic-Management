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
            schedule_next_cleanup();
        }

        SessionManager::~SessionManager() noexcept
        {
            cleanup_timer_.cancel();
        }

        bool SessionManager::ensure_session(const udp::endpoint& endpoint, PacketProtocol protocol)
        {
            auto session_it = endpoint_to_session_.find(endpoint);

            if (session_it != endpoint_to_session_.end())
            {
                LOG_DEBUG("Session already exists for endpoint: " + endpoint.address().to_string() + ":" + std::to_string(endpoint.port()));
                return true;
            }

            auto session_config_opt = RulesManager::get_instance().find_session_config(endpoint, protocol);

            if (session_config_opt)
            {
                const auto& session_config = *session_config_opt;
                create_session(session_config);
                return true;
            }
            else
            {
                LOG_WARNING("Invalid endpoint received: " + endpoint.address().to_string() + ":" + std::to_string(endpoint.port()));
                return false;
            }
        }

        void SessionManager::dispatch_packet_to_session(const udp::endpoint& endpoint, std::shared_ptr<std::vector<uint8_t>> packet, PacketProtocol protocol) const
        {
            const auto session_it = endpoint_to_session_.find(endpoint);
            if (session_it != endpoint_to_session_.end())
            {
                const auto& session = session_it->second;
                LOG_DEBUG("packet routed from: " + endpoint.address().to_string() + ":" + std::to_string(endpoint.port()));
                switch (protocol)
                {
                case PacketProtocol::RTP: session->process_rtp_stream(endpoint, packet); break;
                case PacketProtocol::RTCP: session->process_rtcp_stream(endpoint, packet); break;
                }
            }
        }

        void SessionManager::create_session(const SourceConfigPair& config)
        {
            static constexpr size_t kEndpointsPerSession = 4;
            const auto id = uuid_gen_();
            auto session = std::make_shared<AudioSession>(config, io_context_, id);
            LOG_INFO("Created new session with ID: " + boost::uuids::to_string(session->session_id()));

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
                    LOG_INFO("Removing inactive session "
                        + boost::uuids::to_string(id)
                        + " for endpoint "
                        + kv.first.address().to_string()
                        + ":" + std::to_string(kv.first.port()));

                    return true; // mark for erase
                }

                return false; // keep
            });
        }

        void SessionManager::schedule_next_cleanup()
        {
            static constexpr std::chrono::seconds kCleanupPeriod{ 5 };

            cleanup_timer_.expires_after(kCleanupPeriod);
            cleanup_timer_.async_wait(
                [=](const boost::system::error_code& error)
                {
                    if (error == boost::asio::error::operation_aborted) return;  

                    if (error) LOG_ERROR("Session cleanup timer error: " + error.message());
                    else remove_inactive_sessions();

                    schedule_next_cleanup();
                });
        }
    }
}