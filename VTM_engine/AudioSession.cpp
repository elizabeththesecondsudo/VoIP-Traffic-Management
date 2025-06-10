#include "AudioSession.h"
#include "Rtp.h"
#include "Rtcp.h"
#include "Logger.h"
#include "FrontendBridge.h"
#include "JsonMessageBuilder.h"

namespace VTM
{
    namespace AudioRelay
    {
        AudioSession::AudioSession(const SourceConfigPair& session_config, boost::asio::io_context& io_context, const boost::uuids::uuid& id)
            :m_sessionId(id), m_sessionConfig(session_config), m_endpoints(session_config), m_ioContext(io_context),
            m_translator(std::make_shared<AudioTranscoding::Translator>(m_sessionConfig, m_endpoints, m_sessionId))
        {
            auto msg = FrontendComm::JsonMessageBuilder::session_init(m_sessionConfig, m_sessionId);
            FrontendComm::FrontendBridge::get_instance().send(msg);
        }

        void AudioSession::process_rtp_stream( const udp::endpoint& endpoint, std::shared_ptr<std::vector<uint8_t>> raw_packet)
        {
            auto rtp_packet = std::make_shared<PacketParser::RtpPacket>(*raw_packet);
            if (!rtp_packet->is_packet_rtp()) return;

            uint32_t ssrc = rtp_packet->ssrc();
            AudioSource* src = nullptr;
            const RulesManager::SourceConfig* config = nullptr;

            auto it = m_sources.find(ssrc);
            if (it == m_sources.end())
            {
                Endpoints src_endpoints;
                if (endpoint == m_endpoints.A.rtp &&
                    raw_packet->size() <= m_sessionConfig.first.max_packet_size)
                {
                    config = &m_sessionConfig.first;
                    src_endpoints = m_endpoints.A;
                }
                else if (endpoint == m_endpoints.B.rtp && raw_packet->size() <= m_sessionConfig.second.max_packet_size)
                {
                    config = &m_sessionConfig.second;
                    src_endpoints = m_endpoints.B;
                }
                if (!config) return;

                auto source = std::make_unique<AudioSource>(*config, m_ioContext, m_sessionId, m_translator, src_endpoints);
                source->set_ssrc(ssrc);
                src = source.get();
                m_sources.emplace(ssrc, std::move(source));
                if (raw_packet->size() > config->max_packet_size) return;
            }
            else
            {
                src = it->second.get();
                config = (endpoint == m_endpoints.A.rtp ? &m_sessionConfig.first : &m_sessionConfig.second);
                if (raw_packet->size() > config->max_packet_size) return;
            }

            src->get_rtp_stream(std::move(raw_packet), std::move(rtp_packet));

            auto msg = FrontendComm::JsonMessageBuilder::talking(src->rtp_endpoint(), m_sessionId);
            FrontendComm::FrontendBridge::get_instance().send(msg);
        }

        void AudioSession::process_rtcp_stream(const udp::endpoint& endpoint, std::shared_ptr<std::vector<uint8_t>> raw_packet)
        {
            PacketParser::RtcpCompoundPacket rtcp_compound(*raw_packet);
            if (!rtcp_compound.is_packet_compund_rtcp()) return;

            const auto& packets = rtcp_compound.get_compound();
            if (packets.empty()) return;

            uint32_t compound_ssrc = 0;
            switch (packets.front().type())
            {
            case PacketParser::RtcpPacket::SR:
                compound_ssrc = packets.front().sender_report()->ssrc();
                break;
            case PacketParser::RtcpPacket::RR:
                compound_ssrc = packets.front().reception_report()->ssrc();
                break;
            default:
                return;
            }

            const RulesManager::SourceConfig* config = (endpoint == m_endpoints.A.rtp ? &m_sessionConfig.first : &m_sessionConfig.second);
            auto it = m_sources.find(compound_ssrc);
            if (it == m_sources.end() || raw_packet->size() > config->max_packet_size) return;
            AudioSource* src = it->second.get();
            src->get_rtcp_stream(raw_packet, rtcp_compound);
            check_sources_statuses(packets);
        }

        void AudioSession::check_sources_statuses(const std::vector<PacketParser::RtcpPacket>& compound)
        {
            for (auto const& packet : compound)
            {
                if (packet.type() == PacketParser::RtcpPacket::BYE)
                {
                    if (auto bye = packet.bye(); bye && bye->flag())
                    {
                        const auto& ssrcs = bye->ssrcs();

                        for (uint32_t ssrc : ssrcs)
                        {
                            auto it = m_sources.find(ssrc);
                            if (it != m_sources.end())
                            {
                                auto msg = FrontendComm::JsonMessageBuilder::disconnected(it->second->rtp_endpoint(), m_sessionId);
                                m_sources.erase(it);
                                FrontendComm::FrontendBridge::get_instance().send(msg);
                            }
                        }
                    }
                }
            }

            if (m_sources.empty())
            {
                m_isActive = false;
                auto msg = FrontendComm::JsonMessageBuilder::session_end(m_sessionId);
                FrontendComm::FrontendBridge::get_instance().send(msg);
            }
        }
    }
}

