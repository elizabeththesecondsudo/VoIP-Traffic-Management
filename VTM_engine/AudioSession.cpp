#include "AudioSession.h"
#include "Rtp.h"
#include "RtcpCompoundPacket.h"
#include "Logger.h"
#include "FrontendBridge.h"
#include "JsonMessageBuilder.h"
#include "Typedefs.h"

namespace VTM
{
    namespace AudioRelay
    {
        AudioSession::AudioSession(const SourceConfigPair& session_config, boost::asio::io_context& io_context, boost::uuids::uuid id)
            :session_id_(id), session_config_(session_config), session_endpoints_(session_config), io_context_(io_context),
            translator_(std::make_shared<AudioTranscoding::Translator>(session_config_, session_endpoints_, session_id_))
        {
            auto msg = FrontendComm::JsonMessageBuilder::session_init(session_config_, session_id_);
            FrontendComm::FrontendBridge::get_instance().send(msg);
        }

        void AudioSession::process_rtp_stream(const udp::endpoint& endpoint, std::shared_ptr<std::vector<uint8_t>> raw_packet)
        {
            auto rtp_packet = std::make_unique<PacketParser::RtpPacket>(*raw_packet);
            if (!rtp_packet->is_packet_rtp())
            {
                return;
            }

            const uint32_t ssrc = rtp_packet->ssrc();
            const size_t packet_size = raw_packet->size();

            LOG_DEBUG(std::format("Processing RTP packet. SSRC: {}, Size: {}", ssrc, packet_size));

            const auto [config, endpoints] = resolve_rtp_config(endpoint, packet_size);
            if (!config || !endpoints)
            {
                LOG_ERROR(std::format("Invalid RTP endpoint or oversized packet: {}:{}", endpoint.address().to_string(), endpoint.port()));
                return;
            }

            auto* source = get_or_create_source(ssrc, *config, *endpoints);
            if (!source)
            {
                return;
            }

            LOG_DEBUG(std::format("Delivering RTP packet to AudioSource. SSRC: {}", ssrc));
            source->handle_rtp_packet(std::move(raw_packet), std::move(rtp_packet));

            auto msg = FrontendComm::JsonMessageBuilder::talking(source->rtp_endpoint(), session_id_);
            FrontendComm::FrontendBridge::get_instance().send(msg);
        }

        void AudioSession::process_rtcp_stream(const udp::endpoint& endpoint, std::shared_ptr<std::vector<uint8_t>> raw_packet)
        {
            PacketParser::RtcpCompoundPacket compound(*raw_packet);
            if (!compound.is_packet_compund_rtcp())
            {
                return;
            }

            const auto& packets = compound.compound_packet();
            if (packets.empty())
            {
                return;
            }

            auto compound_ssrc = extract_rtcp_ssrc(packets.front());
            if (!compound_ssrc)
            {
                LOG_ERROR("Failed to extract SSRC from RTCP compound packet.");
                return;
            }

            const auto* config = resolve_rtcp_config(endpoint, raw_packet->size());
            if (!config)
            {
                LOG_ERROR(std::format("Invalid RTCP endpoint or oversized packet. Endpoint: {}:{}", endpoint.address().to_string(), endpoint.port()));
                return;
            }

            auto* source = find_source(*compound_ssrc);
            if (!source)
            {
                LOG_WARNING(std::format("Received RTCP packet for unknown SSRC: {}", *compound_ssrc));
                return;
            }

            source->handle_rtcp_packet(std::move(raw_packet), compound);
            handle_sources_status(packets);
        }

        std::pair<const Config::RulesManager::SourceConfig*, const Endpoints*> AudioSession::resolve_rtp_config(const udp::endpoint& endpoint, size_t packet_size) const
        {
            if (endpoint == session_endpoints_.A.rtp && packet_size <= session_config_.first.max_packet_size) return { &session_config_.first, &session_endpoints_.A };
            if (endpoint == session_endpoints_.B.rtp && packet_size <= session_config_.second.max_packet_size) return { &session_config_.second, &session_endpoints_.B };
            return { nullptr, nullptr };
        }

        AudioSource* AudioSession::get_or_create_source(uint32_t ssrc, const Config::RulesManager::SourceConfig& config, const Endpoints& endpoints)
        {
            auto source_it = sources_.find(ssrc);
            if (source_it != sources_.end())
            {
                return source_it->second.get();
            }

            auto source = std::make_unique<AudioSource>(config, io_context_, session_id_, translator_, endpoints);
            source->setup_ssrc(ssrc);

            auto* source_ptr = source.get();
            sources_.emplace(ssrc, std::move(source));

            LOG_INFO(std::format("Created new AudioSource for SSRC: {}", ssrc));
            return source_ptr;
        }

        std::optional<uint32_t> AudioSession::extract_rtcp_ssrc(const PacketParser::RtcpPacket& packet) const
        {
            using RtcpType = PacketParser::RtcpPacket::RtcpType;

            switch (packet.type())
            {
            case RtcpType::SR: if (auto sr = packet.sender_report(); sr && sr->flag()) return sr->ssrc(); break;
            case RtcpType::RR: if (auto rr = packet.reception_report(); rr && rr->flag()) return rr->ssrc(); break;
            }

            return std::nullopt;
        }

        const Config::RulesManager::SourceConfig* AudioSession::resolve_rtcp_config(const udp::endpoint& endpoint, size_t packet_size) const
        {
            if (endpoint == session_endpoints_.A.rtcp && packet_size <= session_config_.first.max_packet_size) return &session_config_.first;
            if (endpoint == session_endpoints_.B.rtcp && packet_size <= session_config_.second.max_packet_size) return &session_config_.second;
            return nullptr;
        }

        AudioSource* AudioSession::find_source(uint32_t ssrc) const
        {
            auto source_it = sources_.find(ssrc);
            return (source_it != sources_.end()) ? source_it->second.get() : nullptr;
        }

        void AudioSession::handle_sources_status(const std::vector<PacketParser::RtcpPacket>& packets)
        {
            for (const auto& packet : packets)
            {
                if (packet.type() == PacketParser::RtcpPacket::RtcpType::BYE)
                {
                    handle_bye_packet(packet);
                }
            }

            if (sources_.empty())
            {
                end_session();
            }
        }

        void AudioSession::handle_bye_packet(const PacketParser::RtcpPacket& packet)
        {
            auto bye = packet.bye();
            if (!bye || !bye->flag())
            {
                return;
            }

            for (const uint32_t ssrc : bye->ssrcs())
            {
                disconnect_source(ssrc);
            }
        }

        void AudioSession::disconnect_source(uint32_t ssrc)
        {
            auto source_it = sources_.find(ssrc);
            if (source_it == sources_.end())
            {
                return;
            }

            auto msg = FrontendComm::JsonMessageBuilder::disconnected(source_it->second->rtp_endpoint(), session_id_);
            sources_.erase(source_it);
            FrontendComm::FrontendBridge::get_instance().send(msg);
        }

        void AudioSession::end_session()
        {
            is_active_ = false;
            auto msg = FrontendComm::JsonMessageBuilder::session_end(session_id_);
            FrontendComm::FrontendBridge::get_instance().send(msg);
        }
    }
}
