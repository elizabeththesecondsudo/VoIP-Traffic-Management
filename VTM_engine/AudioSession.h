#ifndef AUDIO_SESSION_H
#define AUDIO_SESSION_H

#include <unordered_map>
#include <memory>
#include <boost/uuid/uuid.hpp>
#include <boost/asio/io_context.hpp>
#include "SessionContext.h"
#include "AudioSource.h"
#include "Rtp.h"
#include "RtcpCompoundPacket.h"
#include "Typedefs.h"

namespace VTM
{
    namespace AudioRelay
    {
        class AudioSession
        {
        public:
            AudioSession(const SourceConfigPair& config, boost::asio::io_context& io, boost::uuids::uuid id);
            ~AudioSession() noexcept = default;

        public:
            // Packet Entry Points
            void ProcessRtpStream(const udp::endpoint& endpoint, std::shared_ptr<std::vector<uint8_t>> raw_packet);
            void ProcessRtcpStream(const udp::endpoint& endpoint, std::shared_ptr<std::vector<uint8_t>> raw_packet);

            boost::uuids::uuid Id() const noexcept { return ctx_.id; }
            const SessionEndpoints& Endpoints() const noexcept { return ctx_.endpoints; }
            bool IsActive() const noexcept { return is_active_; }

        private:
            // Helpers
            std::pair<const Config::RulesManager::SourceConfig*, const SessionEndpoints::Endpoints*>
                ResolveRtpConfig(const udp::endpoint& endpoint, size_t packet_size) const;

            const Config::RulesManager::SourceConfig*
                ResolveRtcpConfig(const udp::endpoint& endpoint, size_t packet_size) const;

            AudioSource* GetOrCreateSource(uint32_t ssrc, SessionPeer peer);
            AudioSource* FindSource(uint32_t ssrc) const;

            std::optional<uint32_t> ExtractRtcpSsrc(const PacketParser::RtcpPacket& packet) const;

            void HandleSourcesStatus(const std::vector<PacketParser::RtcpPacket>& packets);
            void DisconnectSource(uint32_t ssrc);
            void EndSession();

        private:
            SessionContext ctx_; // <--- All shared session state here
            std::unordered_map<uint32_t, std::unique_ptr<AudioSource>> sources_;
            bool is_active_ = true;
        };

    }
} 

#endif // AUDIO_SESSION_H
