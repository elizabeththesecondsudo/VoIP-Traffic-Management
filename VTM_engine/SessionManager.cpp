#include "SessionManager.h"
#include "Logger.h"
#include <algorithm>
#include <array>

namespace VTM
{
    namespace AudioRelay
    {
        SessionManager::SessionManager(boost::asio::io_context& io_context)
            :m_ioContext(io_context), gen(), m_cleanupTimer(io_context)
        {
            LOG_INFO("SessionManager initialized.");
            schedule_next_cleanup();
        }

        SessionManager::~SessionManager()
        {
            m_cleanupTimer.cancel();
        }

        bool SessionManager::is_exist(const udp::endpoint& endpoint, bool flag)
        {
            auto itr = m_sessions.find(endpoint);

            if (itr != m_sessions.end())
            {
                LOG_DEBUG("Session already exists for endpoint: " + endpoint.address().to_string() + ":" + std::to_string(endpoint.port()));
                return true;
            }

            auto config_opt = RulesManager::get_instance().find_session_config(endpoint, flag);

            if (config_opt)
            {
                const auto& config = *config_opt;
                create_session(config);
                return true;
            }
            else
            {
                LOG_WARNING("Invalid endpoint received: " + endpoint.address().to_string() + ":" + std::to_string(endpoint.port()));
                return false;
            }
        }

        void SessionManager::route_rtp_packet(const udp::endpoint& endpoint, std::shared_ptr<std::vector<uint8_t>> packet)
        {
            std::shared_ptr<AudioSession> session = m_sessions.at(endpoint);
            if (session)
            {
                LOG_DEBUG("RTP packet routed from: " + endpoint.address().to_string() + ":" + std::to_string(endpoint.port()));
                session->process_rtp_stream(endpoint, packet);
            }
        }

        void SessionManager::route_rtcp_packet(const udp::endpoint& endpoint, std::shared_ptr<std::vector<uint8_t>> packet)
        {
            std::shared_ptr<AudioSession> session = m_sessions.at(endpoint);
            if (session)
            {
                LOG_DEBUG("RTCP packet routed from: " + endpoint.address().to_string() + ":" + std::to_string(endpoint.port()));
                session->process_rtcp_stream(endpoint, packet);
            }
        }

        void SessionManager::create_session(const SourceConfigPair& config)
        {
            boost::uuids::uuid id = gen();
            auto session = std::make_shared<AudioSession>(config, m_ioContext, id);
            LOG_INFO("Created new session with ID: " + boost::uuids::to_string(session->session_id()));

            const auto& endpoints = session->endpoints();  
            const udp::endpoint a_rtp = endpoints.A.rtp;
            const udp::endpoint b_rtp = endpoints.B.rtp;
            const udp::endpoint a_rtcp = endpoints.A.rtcp;
            const udp::endpoint b_rtcp = endpoints.B.rtcp;

            m_sessions.emplace(a_rtp, session);
            m_sessions.emplace(b_rtp, session);
            m_sessions.emplace(a_rtcp, session);
            m_sessions.emplace(b_rtcp, session);
        }

        void SessionManager::cleanup_inactive_sessions()
        {
            for (auto it = m_sessions.begin(); it != m_sessions.end(); )
            {
                auto& session = it->second;
                if (!session->is_active())
                {
                    LOG_INFO("Removing inactive session "
                        + boost::uuids::to_string(session->session_id())
                        + " for endpoint "
                        + it->first.address().to_string()
                        + ":" + std::to_string(it->first.port()));

                    it = m_sessions.erase(it);
                }
                else
                {
                    ++it;
                }
            }
        }

        void SessionManager::schedule_next_cleanup()
        {
            using namespace std::chrono_literals;

            m_cleanupTimer.expires_after(5s);
            m_cleanupTimer.async_wait(
                [this](const boost::system::error_code& ec)
                {
                    if (ec == boost::asio::error::operation_aborted)
                        return;  

                    if (ec)
                    {
                        LOG_ERROR("Session cleanup timer error: " + ec.message());
                        schedule_next_cleanup();
                    }
                    else
                    {
                        cleanup_inactive_sessions();
                    }

                    schedule_next_cleanup();
                });
        }
    }
}