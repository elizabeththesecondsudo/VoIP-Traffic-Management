#ifndef AUDIO_SESSION_H
#define AUDIO_SESSION_H

#include <boost/uuid/uuid.hpp>
#include <memory>
#include <unordered_map>
#include "RulesConfig.h"
#include "AudioSource.h"
#include "Translator.h"
#include "Endpoints.h"

namespace VTM
{
    namespace AudioRelay
    {
        class AudioSession
        {
        public:
            // === Lifecycle ===
            AudioSession(const std::pair<Config::RulesManager::SourceConfig, Config::RulesManager::SourceConfig>& session_config, boost::asio::io_context& io_context, boost::uuids::uuid id);
            ~AudioSession() noexcept = default;

        public:
            // === Public API ===
            void ProcessRtpStream(const boost::asio::ip::udp::endpoint& endpoint, std::shared_ptr<std::vector<uint8_t>> raw_packet);
            void ProcessRtcpStream(const boost::asio::ip::udp::endpoint& endpoint, std::shared_ptr<std::vector<uint8_t>> raw_packet);

        public:
            // === Getters ===
            boost::uuids::uuid Id() const noexcept { return session_id_; }
            const SessionEndpoints& Endpoints() const noexcept { return session_endpoints_; }
            bool IsActive() const noexcept { return is_active_; }

        private:
            // === Internal logic ===
            std::pair<const Config::RulesManager::SourceConfig*, const SessionEndpoints::Endpoints*> ResolveRtpConfig(const boost::asio::ip::udp::endpoint& endpoint, size_t packet_size) const;
            AudioSource* GetOrCreateSource(uint32_t ssrc, const Config::RulesManager::SourceConfig& config, const SessionEndpoints::Endpoints& endpoints);
            std::optional<uint32_t> ExtractRtcpSsrc(const PacketParser::RtcpPacket& packet) const;
            const Config::RulesManager::SourceConfig* ResolveRtcpConfig(const boost::asio::ip::udp::endpoint& endpoint, size_t packet_size) const;
            AudioSource* FindSource(uint32_t ssrc) const;
            void HandleSourcesStatus(const std::vector<PacketParser::RtcpPacket>& packet);
            void HandleByePacket(const PacketParser::RtcpPacket& packet);
            void DisconnectSource(uint32_t ssrc);
            void EndSession();

        private:
            // === Internal state ===
            const boost::uuids::uuid session_id_;
            const std::pair<Config::RulesManager::SourceConfig, Config::RulesManager::SourceConfig> session_config_;
            const SessionEndpoints session_endpoints_;
            boost::asio::io_context& io_context_;
            std::shared_ptr<AudioTranscoding::Translator> translator_;
            std::unordered_map<uint32_t, std::unique_ptr<AudioSource>> sources_;
            bool is_active_ = true;
        };
    }
}

#endif // AUDIO_SESSION_H
