#ifndef AUDIO_SOURCE_H
#define AUDIO_SOURCE_H

#include "RulesConfig.h"
#include <string>
#include <boost/uuid/uuid.hpp>
#include <boost/asio/awaitable.hpp>
#include "Rtp.h"
#include "RtcpCompoundPacket.h"
#include "JitterBuffer.h"
#include "Translator.h"
#include "Monitor.h"

namespace VTM
{
    namespace AudioRelay
    {
        class AudioSource
        {
        public:
            // === Supporting structures ===
            struct SequenceTracking
            {
                uint16_t base = 0;
                uint16_t last_seen = 0;
                uint32_t wrap_cycles = 0;
            };

        public:
            // === Lifecycle ===
            AudioSource(const Config::RulesManager::SourceConfig& config, boost::asio::io_context& io_context, boost::uuids::uuid id, const std::shared_ptr<AudioTranscoding::Translator>& translator, const SessionEndpoints::Endpoints& endpoints);
            ~AudioSource() noexcept;

        public:
            // === Public API ===
            void HandleRtpPacket(std::shared_ptr<std::vector<uint8_t>> buffer, std::unique_ptr<PacketParser::RtpPacket> rtp_obj);
            void HandleRtcpPacket(std::shared_ptr<std::vector<uint8_t>> buffer, const PacketParser::RtcpCompoundPacket& compound);
            void SetupSsrc(uint32_t ssrc);

        public:
            // === Getters ===
            const boost::asio::ip::udp::endpoint& RtpEndpoint() const noexcept { return endpoints_.rtp; }
            const boost::asio::ip::udp::endpoint& RtcpEndpoint() const noexcept { return endpoints_.rtcp; }

        private:
            // === Internal logic ===
            void InitializeRtpTracking(const PacketParser::RtpPacket& packet);
            boost::asio::awaitable<void> PlayoutLoop();

        private:
            // === Internal state ===
            const SessionEndpoints::Endpoints endpoints_;
            SequenceTracking sequence_tracking_;
            std::string codec_;
            PacketHandler::JitterBuffer jitter_buffer_;
            boost::asio::steady_timer playout_timer_;
            std::shared_ptr<AudioTranscoding::Translator> translator_;
            const boost::uuids::uuid session_id_;
            QoS::Monitor stream_monitor_;
        };
    }
}

#endif // AUDIO_SOURCE_H
