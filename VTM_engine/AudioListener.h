#ifndef AUDIO_LISTENER_H
#define AUDIO_LISTENER_H

#include <vector>
#include <boost/asio.hpp>
#include "SessionManager.h"

namespace VTM
{
    namespace AudioRelay
    {
        namespace net = boost::asio;

        class AudioListener
        {
        public:
            AudioListener(net::io_context&);
            ~AudioListener() = default;
            const std::vector<std::shared_ptr<udp::socket>>& rtp_sockets() const { return m_rtpSockets; }
            const std::vector<std::shared_ptr<udp::socket>>& rtcp_sockets() const { return m_rtcpSockets; }

        private:
            void generate_rtp_sockets();
            void generate_rtcp_sockets();
            void handle_rtp_receive(std::shared_ptr<udp::socket>);
            void handle_rtcp_receive(std::shared_ptr<udp::socket>);

            net::io_context& m_ioContext;
            std::vector<std::shared_ptr<udp::socket>> m_rtpSockets;
            std::vector<std::shared_ptr<udp::socket>> m_rtcpSockets;
            SessionManager m_sessionManager;
            size_t m_bufferMtu;
            udp::endpoint m_RtpRemoteEndpoint;
            udp::endpoint m_RtcpRemoteEndpoint;
        };
    }
}

#endif // !AUDIO_LISTENER_H
