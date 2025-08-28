#ifndef AUDIO_SENDER_H
#define AUDIO_SENDER_H

#include <boost/asio.hpp>
#include "SocketRegistry.h"
#include "PacketProtocol.h"

namespace VTM 
{
    namespace AudioRelay 
    {
        class AudioSender 
        {
        public:
            AudioSender(SocketRegistry& socket_registry) noexcept;
            ~AudioSender() noexcept = default;

            void send_packet(PacketProtocol protocol, std::shared_ptr<std::vector<uint8_t>> packet, const boost::asio::ip::udp::endpoint& destination_endpoint);

        private:
            SocketRegistry& socket_registry_;
        };
    }
}

#endif // !AUDIO_SENDER_H
