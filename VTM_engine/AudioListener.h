#ifndef AUDIO_LISTENER_H
#define AUDIO_LISTENER_H

#include <boost/asio.hpp>
#include <memory>
#include <vector>
#include "SocketRegistry.h"
#include "SessionManager.h"
#include "PacketProtocol.h"
#include "RulesConfig.h"

namespace VTM 
{
    namespace AudioRelay 
    {
        class AudioListener 
        {
        public:
            AudioListener(boost::asio::io_context& io_context, SocketRegistry& socket_registry);
            ~AudioListener() noexcept = default;

            void rebuild_receivers();

        private:
            void start_receives(PacketProtocol protocol);
            void receive_loop(PacketProtocol protocol, std::shared_ptr<boost::asio::ip::udp::socket> socket);

            boost::asio::io_context& io_context_;
            SocketRegistry& socket_registry_;
            SessionManager session_manager_;
            size_t max_receive_size_ = 0;
            boost::asio::ip::udp::endpoint rtp_remote_endpoint_;
            boost::asio::ip::udp::endpoint rtcp_remote_endpoint_;
        };
    }
} 

#endif // !AUDIO_LISTENER_H
