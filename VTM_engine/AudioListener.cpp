#include "RulesConfig.h"
#include "Logger.h"
#include "AudioListener.h"

namespace VTM
{
    namespace AudioRelay
    {
        AudioListener::AudioListener(net::io_context& io_context) :m_ioContext(io_context), m_sessionManager(io_context)
        {
            LOG_INFO("Initializing VoIP Traffic Managment...");

            m_bufferMtu = RulesManager::get_instance().find_biggest_mtu();

            generate_rtp_sockets();
            generate_rtcp_sockets();

            for (auto& rtp_socket : m_rtpSockets)
                handle_rtp_receive(rtp_socket);
            for (auto& rtcp_socket : m_rtcpSockets)
                handle_rtcp_receive(rtcp_socket);
        }

        void AudioListener::generate_rtcp_sockets()
        {
            std::unordered_set<int> rtcp_ports = RulesManager::get_instance().get_rtcp_streams_ports();
            m_rtcpSockets.reserve(rtcp_ports.size());
            for (int rtcp_port : rtcp_ports)
            {
                udp::endpoint endpoint(udp::v4(), rtcp_port);
                auto socket = std::make_shared<udp::socket>(m_ioContext, endpoint);
                m_rtcpSockets.push_back(std::move(socket));
                LOG_INFO("RTCP socket created on port: " + std::to_string(rtcp_port));
            }
        }

        void AudioListener::generate_rtp_sockets()
        {
            std::unordered_set<int> rtp_ports = RulesManager::get_instance().get_rtp_streams_ports();
            m_rtpSockets.reserve(rtp_ports.size());
            for (int rtp_port : rtp_ports)
            {
                udp::endpoint endpoint(udp::v4(), rtp_port);
                auto socket = std::make_shared<udp::socket>(m_ioContext, endpoint);
                m_rtpSockets.push_back(std::move(socket));
                LOG_INFO("RTP socket created on port: " + std::to_string(rtp_port));
            }
        }

        void AudioListener::handle_rtp_receive(std::shared_ptr<udp::socket> socket)
        {
            auto rtp_recv_buffer = std::make_shared<std::vector<uint8_t>>(m_bufferMtu);

            socket->async_receive_from(boost::asio::buffer(*rtp_recv_buffer), m_RtpRemoteEndpoint,
                [=](const boost::system::error_code& error, size_t bytes_transferred)
                {
                    handle_rtp_receive(socket);

                    if (!error)
                    {
                        rtp_recv_buffer->resize(bytes_transferred);

                        LOG_DEBUG("Received RTP packet of " + std::to_string(bytes_transferred) + " bytes from " + 
                            m_RtpRemoteEndpoint.address().to_string() + ":" + std::to_string(m_RtpRemoteEndpoint.port()));

                        if (m_sessionManager.is_exist(m_RtpRemoteEndpoint, true))
                        {
                            m_sessionManager.route_rtp_packet(m_RtpRemoteEndpoint, rtp_recv_buffer);
                        }
                        else
                        {
                            LOG_WARNING("RTP packet received from unknown source: " + m_RtpRemoteEndpoint.address().to_string() + ":" + std::to_string(m_RtpRemoteEndpoint.port()));
                        }
                    }
                    else
                    {
                        LOG_ERROR("RTP receive error: " + error.message());
                    }
                });
        }

        void AudioListener::handle_rtcp_receive(std::shared_ptr<udp::socket> socket)
        {
            auto rtcp_recv_buffer = std::make_shared<std::vector<uint8_t>>(m_bufferMtu);

            socket->async_receive_from(boost::asio::buffer(*rtcp_recv_buffer), m_RtcpRemoteEndpoint,
                [=](const boost::system::error_code& error, size_t bytes_transferred)
                {
                    handle_rtcp_receive(socket);

                    if (!error)
                    {
                        rtcp_recv_buffer->resize(bytes_transferred);

                        LOG_DEBUG("Received RTCP packet of " + std::to_string(bytes_transferred) + " bytes from " + 
                            m_RtcpRemoteEndpoint.address().to_string() + ":" + std::to_string(m_RtcpRemoteEndpoint.port()));

                        if (m_sessionManager.is_exist(m_RtcpRemoteEndpoint, false))
                        {
                            m_sessionManager.route_rtcp_packet(m_RtcpRemoteEndpoint, rtcp_recv_buffer);
                        }
                        else
                        {
                            LOG_WARNING("packet received from unknown source: " + m_RtcpRemoteEndpoint.address().to_string() + ":" + std::to_string(m_RtcpRemoteEndpoint.port()));
                        }
                    }
                    else
                    {
                        LOG_ERROR("RTCP receive error: " + error.message());
                    }
                });
        }
    }
}