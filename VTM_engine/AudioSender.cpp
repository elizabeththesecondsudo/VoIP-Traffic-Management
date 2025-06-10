#include "RulesConfig.h"
#include "Logger.h"
#include "AudioSender.h"

namespace VTM
{
    namespace AudioRelay
    {
        AudioSender::AudioSender(net::io_context& io_context) :m_ioContext(io_context)
        {

        }

        void AudioSender::handle_rtp_send(std::shared_ptr<std::vector<uint8_t>> packet, const udp::endpoint& dest_endpoint, int port)
        {
            auto socket = get_rtp_socket(port);

            if (socket)
            {
                socket->async_send_to(boost::asio::buffer(*packet), dest_endpoint,
                    [this, dest_endpoint](const boost::system::error_code& error, size_t bytes_sent)
                    {
                        if (!error)
                        {
                            LOG_DEBUG("Sent RTP packet of " + std::to_string(bytes_sent) + " bytes to " + 
                                dest_endpoint.address().to_string() + ":" + std::to_string(dest_endpoint.port()));
                        }
                        else
                        {
                            LOG_ERROR("RTP send error: " + error.message());
                        }
                    });
            }
        }

        void AudioSender::handle_rtcp_send(std::shared_ptr<std::vector<uint8_t>> packet, const udp::endpoint& dest_endpoint, int port)
        {
            auto socket = get_rtcp_socket(port);

            if (socket)
            {
                socket->async_send_to(boost::asio::buffer(*packet), dest_endpoint,
                    [this, dest_endpoint](const boost::system::error_code& error, size_t bytes_sent)
                    {
                        if (!error)
                        {
                            LOG_DEBUG("Sent RTCP packet of " + std::to_string(bytes_sent) + " bytes to " + 
                                dest_endpoint.address().to_string() + ":" + std::to_string(dest_endpoint.port()));
                        }
                        else
                        {
                            LOG_ERROR("RTCP send error: " + error.message());
                        }
                    });
            }
        }

        std::shared_ptr<udp::socket> AudioSender::get_rtp_socket(int port)
        {
            LOG_DEBUG("Searching for RTP socket on port: " + std::to_string(port));
            for (const auto& socket : m_rtpSockets)
            {
                if (socket->local_endpoint().port() == port)
                    return socket;
            }
            LOG_WARNING("RTP socket not found on port: " + std::to_string(port));
            return nullptr;
        }

        std::shared_ptr<udp::socket> AudioSender::get_rtcp_socket(int port)
        {
            LOG_DEBUG("Searching for RTCP socket on port: " + std::to_string(port));
            for (const auto& socket : m_rtcpSockets)
            {
                if (socket->local_endpoint().port() == port)
                    return socket;
            }
            LOG_WARNING("RTCP socket not found on port: " + std::to_string(port));
            return nullptr;
        }

        void AudioSender::set_rtp_sockets(const std::vector<std::shared_ptr<udp::socket>>& sockets)
        {
            m_rtpSockets = sockets;
        }
        void AudioSender::set_rtcp_sockets(const std::vector<std::shared_ptr<udp::socket>>& sockets)
        {
            m_rtcpSockets = sockets;
        }
    }
}