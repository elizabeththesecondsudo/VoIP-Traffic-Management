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
            auto msg = FrontendComm::JsonMessageBuilder::SessionInit(session_config_, session_id_);
            FrontendComm::FrontendBridge::Instance().Send(msg);
        }

        void AudioSession::ProcessRtpStream(const udp::endpoint& endpoint, std::shared_ptr<std::vector<uint8_t>> raw_packet)
        {
            auto result = PacketParser::RtpParser::Parse(*raw_packet);
            if (!result)
            {
                LOG_ERROR(result.error().What());
                return;
            }
            auto rtp_packet = std::make_unique<PacketParser::RtpPacket>(std::move(*result));

            const uint32_t ssrc = rtp_packet->Header().ssrc;
            const size_t packet_size = raw_packet->size();

            LOG_DEBUG(std::format("Processing RTP packet. SSRC: {}, Size: {}", ssrc, packet_size));

            const auto [config, endpoints] = ResolveRtpConfig(endpoint, packet_size);
            if (!config || !endpoints)
            {
                LOG_ERROR(std::format("Invalid RTP endpoint or oversized packet: {}:{}", endpoint.address().to_string(), endpoint.port()));
                return;
            }

            auto* source = GetOrCreateSource(ssrc, *config, *endpoints);
            if (!source) return;

            LOG_DEBUG(std::format("Delivering RTP packet to AudioSource. SSRC: {}", ssrc));
            source->HandleRtpPacket(std::move(raw_packet), std::move(rtp_packet));

            auto msg = FrontendComm::JsonMessageBuilder::Talking(source->RtpEndpoint(), session_id_);
            FrontendComm::FrontendBridge::Instance().Send(msg);
        }

        void AudioSession::ProcessRtcpStream(const udp::endpoint& endpoint, std::shared_ptr<std::vector<uint8_t>> raw_packet)
        {
            auto result = PacketParser::RtcpCompoundPacketParser::Parse(*raw_packet);
            if (!result)
            {
                LOG_ERROR(result.error().What());
                return;
            }
            auto compound = std::move(*result);

            const auto& packets = compound.CompoundPacket();
            if (packets.empty()) return;

            auto compound_ssrc = ExtractRtcpSsrc(packets.front());
            if (!compound_ssrc)
            {
                LOG_ERROR("Failed to extract SSRC from RTCP compound packet.");
                return;
            }

            const auto* config = ResolveRtcpConfig(endpoint, raw_packet->size());
            if (!config)
            {
                LOG_ERROR(std::format("Invalid RTCP endpoint or oversized packet. Endpoint: {}:{}", endpoint.address().to_string(), endpoint.port()));
                return;
            }

            auto* source = FindSource(*compound_ssrc);
            if (!source)
            {
                LOG_WARNING(std::format("Received RTCP packet for unknown SSRC: {}", *compound_ssrc));
                return;
            }

            source->HandleRtcpPacket(std::move(raw_packet), compound);
            HandleSourcesStatus(packets);
        }

        std::pair<const Config::RulesManager::SourceConfig*, const SessionEndpoints::Endpoints*> AudioSession::ResolveRtpConfig(const udp::endpoint& endpoint, size_t packet_size) const
        {
            if (endpoint == session_endpoints_.A.rtp && packet_size <= session_config_.first.max_packet_size) return { &session_config_.first, &session_endpoints_.A };
            if (endpoint == session_endpoints_.B.rtp && packet_size <= session_config_.second.max_packet_size) return { &session_config_.second, &session_endpoints_.B };
            return { nullptr, nullptr };
        }

        AudioSource* AudioSession::GetOrCreateSource(uint32_t ssrc, const Config::RulesManager::SourceConfig& config, const SessionEndpoints::Endpoints& endpoints)
        {
            auto source_it = sources_.find(ssrc);
            if (source_it != sources_.end())
            {
                return source_it->second.get();
            }

            auto source = std::make_unique<AudioSource>(config, io_context_, session_id_, translator_, endpoints);
            source->SetupSsrc(ssrc);

            auto* source_ptr = source.get();
            sources_.emplace(ssrc, std::move(source));

            LOG_INFO(std::format("Created new AudioSource for SSRC: {}", ssrc));
            return source_ptr;
        }

        std::optional<uint32_t> AudioSession::ExtractRtcpSsrc(const PacketParser::RtcpPacket& packet) const
        {
            return std::visit([](const auto& pkt) -> std::optional<uint32_t>
            {
                    using T = std::decay_t<decltype(pkt)>;

                    if constexpr (std::is_same_v<T, PacketParser::RtcpSenderReport>)
                    {
                        return pkt.Ssrc();
                    }
                    else if constexpr (std::is_same_v<T, PacketParser::RtcpReceptionReport>)
                    {
                        return pkt.Ssrc();
                    }

                    return std::nullopt;
               
            }, packet.TypeInfo());

            return std::nullopt;
        }

        const Config::RulesManager::SourceConfig* AudioSession::ResolveRtcpConfig(const udp::endpoint& endpoint, size_t packet_size) const
        {
            if (endpoint == session_endpoints_.A.rtcp && packet_size <= session_config_.first.max_packet_size) return &session_config_.first;
            if (endpoint == session_endpoints_.B.rtcp && packet_size <= session_config_.second.max_packet_size) return &session_config_.second;
            return nullptr;
        }

        AudioSource* AudioSession::FindSource(uint32_t ssrc) const
        {
            auto source_it = sources_.find(ssrc);
            return (source_it != sources_.end()) ? source_it->second.get() : nullptr;
        }

        void AudioSession::HandleSourcesStatus(const std::vector<PacketParser::RtcpPacket>& packets)
        {
            for (const auto& packet : packets)
            {
                std::visit([this](const auto& pkt)
                    {
                        using T = std::decay_t<decltype(pkt)>;
                        if constexpr (std::is_same_v<T, PacketParser::RtcpBye>)
                        {
                            for (const uint32_t ssrc : pkt.Ssrcs())
                            {
                                DisconnectSource(ssrc);
                            }
                        }
                    }, packet.TypeInfo());
            }

            if (sources_.empty())
            {
                EndSession();
            }
        }

        void AudioSession::HandleByePacket(const PacketParser::RtcpPacket& packet)
        {
            std::visit([this](const auto& pkt)
                {
                    using T = std::decay_t<decltype(pkt)>;
                    if constexpr (std::is_same_v<T, PacketParser::RtcpBye>)
                    {
                        for (const uint32_t ssrc : pkt.Ssrcs())
                        {
                            DisconnectSource(ssrc);
                        }
                    }
                }, packet.TypeInfo());
        }

        void AudioSession::DisconnectSource(uint32_t ssrc)
        {
            auto source_it = sources_.find(ssrc);
            if (source_it == sources_.end()) return;

            auto msg = FrontendComm::JsonMessageBuilder::Disconnected(source_it->second->RtpEndpoint(), session_id_);
            sources_.erase(source_it);
            FrontendComm::FrontendBridge::Instance().Send(msg);
        }

        void AudioSession::EndSession()
        {
            is_active_ = false;
            auto msg = FrontendComm::JsonMessageBuilder::SessionEnd(session_id_);
            FrontendComm::FrontendBridge::Instance().Send(msg);
        }
    }
}
