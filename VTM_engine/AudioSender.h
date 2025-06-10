#pragma once
#include <vector>
#include <boost/asio.hpp>

namespace VTM
{
    namespace AudioRelay
    {
        namespace net = boost::asio;
        using namespace boost::asio::ip;

        class AudioSender
        {
        public:
            AudioSender(net::io_context&);
            ~AudioSender() = default;
            void handle_rtp_send(std::shared_ptr<std::vector<uint8_t>>, const udp::endpoint&, int);
            void handle_rtcp_send(std::shared_ptr<std::vector<uint8_t>>, const udp::endpoint&, int);
            std::shared_ptr<udp::socket> get_rtp_socket(int);
            std::shared_ptr<udp::socket> get_rtcp_socket(int);
            void set_rtp_sockets(const std::vector<std::shared_ptr<udp::socket>>&);
            void set_rtcp_sockets(const std::vector<std::shared_ptr<udp::socket>>&);

        private:
            net::io_context& m_ioContext;
            std::vector<std::shared_ptr<udp::socket>> m_rtpSockets;
            std::vector<std::shared_ptr<udp::socket>> m_rtcpSockets;
        };
    }
}