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

namespace VTM
{
    namespace AudioRelay
    {

        class AudioSession
        {
        public:
            using SourceConfigPair = std::pair<RulesManager::SourceConfig, RulesManager::SourceConfig>;

            AudioSession(const SourceConfigPair&, boost::asio::io_context&, const boost::uuids::uuid&);
            ~AudioSession() = default;

            void process_rtp_stream(const udp::endpoint&, std::shared_ptr<std::vector<uint8_t>>);
            void process_rtcp_stream(const udp::endpoint&, std::shared_ptr<std::vector<uint8_t>>);

            boost::uuids::uuid session_id() const { return m_sessionId; }
            const SessionEndpoints& endpoints() const { return m_endpoints; }
            bool is_active() const { return m_isActive; }

        private:
            void check_sources_statuses(const std::vector<PacketParser::RtcpPacket>&);

            const boost::uuids::uuid m_sessionId;
            const SourceConfigPair m_sessionConfig;
            const SessionEndpoints m_endpoints;
            boost::asio::io_context& m_ioContext;
            std::shared_ptr<AudioTranscoding::Translator> m_translator;
            std::unordered_map<uint32_t, std::unique_ptr<AudioSource>> m_sources;
            bool m_isActive = true;
        };

    } 
} 

#endif // AUDIOSESSION_H
