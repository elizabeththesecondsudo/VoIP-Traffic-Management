#ifndef AUDIOSESSION_H
#define AUDIOSESSION_H

#include "RulesConfig.h"
#include "AudioSource.h"
#include "Translator.h"
#include "Endpoints.h"
#include <boost/asio.hpp>
#include <boost/uuid/uuid.hpp>
#include <memory>
#include <unordered_map>
#include "PacketProtocol.h"

namespace VTM
{
    namespace AudioRelay
    {
        class AudioSession
        {
        public:
            AudioSession(const std::pair<RulesManager::SourceConfig, RulesManager::SourceConfig>& session_config, boost::asio::io_context& io_context, boost::uuids::uuid id);
            ~AudioSession() noexcept = default;

            void process_stream(const boost::asio::ip::udp::endpoint& endpoint, std::shared_ptr<std::vector<uint8_t>> raw_packet, PacketProtocol protocol);

            boost::uuids::uuid session_id() const noexcept { return session_id_; }
            const SessionEndpoints& session_endpoints() const noexcept { return session_endpoints_; }
            bool is_active() const noexcept { return is_active_; }

        private:
            void process_rtp_stream(const boost::asio::ip::udp::endpoint& endpoint, std::shared_ptr<std::vector<uint8_t>> raw_packet);
            void process_rtcp_stream(const boost::asio::ip::udp::endpoint& endpoint, std::shared_ptr<std::vector<uint8_t>> raw_packet);
            std::pair<const RulesManager::SourceConfig*, const Endpoints*> resolve_rtp_config(const boost::asio::ip::udp::endpoint& endpoint, size_t packet_size) const;
            AudioSource* get_or_create_source(uint32_t ssrc, const RulesManager::SourceConfig& config, const Endpoints& endpoints);
            std::optional<uint32_t> extract_rtcp_ssrc(const PacketParser::RtcpPacket& packet) const;
            const RulesManager::SourceConfig* resolve_rtcp_config(const boost::asio::ip::udp::endpoint& endpoint, size_t packet_size) const;
            AudioSource* find_source(uint32_t ssrc) const;
            void handle_sources_status(const std::vector<PacketParser::RtcpPacket>& packets);
            void handle_bye_packet(const PacketParser::RtcpPacket& packet);
            void disconnect_source(uint32_t ssrc);
            void end_session();

            const boost::uuids::uuid session_id_;
            const std::pair<RulesManager::SourceConfig, RulesManager::SourceConfig> session_config_;
            const SessionEndpoints session_endpoints_;
            boost::asio::io_context& io_context_;
            std::shared_ptr<AudioTranscoding::Translator> translator_;
            std::unordered_map<uint32_t, std::unique_ptr<AudioSource>> sources_;
            bool is_active_ = true;
        };
    } 
} 

#endif // AUDIOSESSION_H
