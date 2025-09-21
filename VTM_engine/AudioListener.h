#ifndef AUDIO_LISTENER_H
#define AUDIO_LISTENER_H

#include <memory>
#include <vector>
#include <boost/asio/awaitable.hpp>
#include "SocketRegistry.h"
#include "SessionManager.h"
#include "PacketProtocol.h"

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
            boost::asio::awaitable<void> receive_loop(PacketProtocol protocol, std::vector<uint8_t>& recv_buffer);

            boost::asio::io_context& io_context_;
            SocketRegistry& socket_registry_;
            SessionManager session_manager_;
            size_t max_receive_size_;
            std::vector<uint8_t> rtp_recv_buffer_;
            std::vector<uint8_t> rtcp_recv_buffer_;
        };
    }
}

#endif // !AUDIO_LISTENER_H
