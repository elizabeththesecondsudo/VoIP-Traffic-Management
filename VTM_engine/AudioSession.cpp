#include "AudioSession.h"
#include "FrontendBridge.h"
#include "JsonMessageBuilder.h"
#include "Logger.h"

namespace VTM
{
    namespace AudioRelay
    {

        AudioSession::AudioSession(const SourceConfigPair& config, boost::asio::io_context& io_context, boost::uuids::uuid id)
            : ctx_(config, io_context, id)
        {
            auto msg = FrontendComm::JsonMessageBuilder::SessionInit(ctx_.config, ctx_.id);
            FrontendComm::FrontendBridge::Instance().Send(msg);
        }

        void AudioSession::ProcessRtpStream(const udp::endpoint& endpoint, std::shared_ptr<std::vector<uint8_t>> raw_packet)
        {
            auto parsed = PacketParser::RtpParser::Parse(*raw_packet);
            if (!parsed)
            {
                LOG_ERROR("RTP parse failed: {}", parsed.error().What());
                return;
            }

            auto rtp = std::make_unique<PacketParser::RtpPacket>(std::move(*parsed));
            uint32_t ssrc = rtp->Header().ssrc;
            size_t size = raw_packet->size();

            auto [config, endpoints] = ResolveRtpConfig(endpoint, size);
            if (!config || !endpoints)
            {
                LOG_ERROR("Invalid RTP endpoint {}", endpoint.port());
                return;
            }

            SessionPeer peer = (endpoints == &ctx_.endpoints.A) ? SessionPeer::A : SessionPeer::B;
            auto* source = GetOrCreateSource(ssrc, peer);
            source->HandleRtpPacket(std::move(raw_packet), std::move(rtp));

            auto msg = FrontendComm::JsonMessageBuilder::Talking(source->RtpEndpoint(), ctx_.id);
            FrontendComm::FrontendBridge::Instance().Send(msg);
        }

        void AudioSession::ProcessRtcpStream(const udp::endpoint& endpoint, std::shared_ptr<std::vector<uint8_t>> raw_packet)
        {
            auto parsed = PacketParser::RtcpCompoundPacketParser::Parse(*raw_packet);
            if (!parsed)
            {
                LOG_ERROR("RTCP parse failed: {}", parsed.error().What());
                return;
            }

            auto compound = std::move(*parsed);
            if (compound.CompoundPacket().empty()) return;

            auto ssrc_opt = ExtractRtcpSsrc(compound.CompoundPacket().front());
            if (!ssrc_opt) return;

            auto* source = FindSource(*ssrc_opt);
            if (!source) return;

            source->HandleRtcpPacket(std::move(raw_packet), compound);
            HandleSourcesStatus(compound.CompoundPacket());
        }

        std::pair<const Config::RulesManager::SourceConfig*, const SessionEndpoints::Endpoints*>
            AudioSession::ResolveRtpConfig(const udp::endpoint& endpoint, size_t size) const
        {
            if (endpoint == ctx_.endpoints.A.rtp && size <= ctx_.config.first.max_packet_size)
                return { &ctx_.config.first, &ctx_.endpoints.A };

            if (endpoint == ctx_.endpoints.B.rtp && size <= ctx_.config.second.max_packet_size)
                return { &ctx_.config.second, &ctx_.endpoints.B };

            return { nullptr, nullptr };
        }

        const Config::RulesManager::SourceConfig*
            AudioSession::ResolveRtcpConfig(const udp::endpoint& endpoint, size_t size) const
        {
            if (endpoint == ctx_.endpoints.A.rtcp && size <= ctx_.config.first.max_packet_size)
                return &ctx_.config.first;

            if (endpoint == ctx_.endpoints.B.rtcp && size <= ctx_.config.second.max_packet_size)
                return &ctx_.config.second;

            return nullptr;
        }

        AudioSource* AudioSession::GetOrCreateSource(uint32_t ssrc, SessionPeer peer)
        {
            auto it = sources_.find(ssrc);
            if (it != sources_.end())
                return it->second.get();

            auto src = std::make_unique<AudioSource>(ctx_, peer);
            src->SetupSsrc(ssrc);

            AudioSource* ptr = src.get();
            sources_.emplace(ssrc, std::move(src));
            return ptr;
        }

        AudioSource* AudioSession::FindSource(uint32_t ssrc) const
        {
            auto it = sources_.find(ssrc);
            return (it != sources_.end()) ? it->second.get() : nullptr;
        }

        std::optional<uint32_t> AudioSession::ExtractRtcpSsrc(const PacketParser::RtcpPacket& packet) const
        {
            return std::visit([](const auto& pkt) -> std::optional<uint32_t>
                {
                    using T = std::decay_t<decltype(pkt)>;

                    if constexpr (std::is_same_v<T, PacketParser::RtcpSenderReport>)
                        return pkt.Ssrc();

                    else if constexpr (std::is_same_v<T, PacketParser::RtcpReceptionReport>)
                        return pkt.Ssrc();

                    else
                        return std::nullopt;

                }, packet.TypeInfo());
        }

        void AudioSession::HandleSourcesStatus(const std::vector<PacketParser::RtcpPacket>& packets)
        {
            for (auto& pkt : packets)
            {
                std::visit([this](const auto& p)
                    {
                        using T = std::decay_t<decltype(p)>;
                        if constexpr (std::is_same_v<T, PacketParser::RtcpBye>)
                        {
                            for (uint32_t s : p.Ssrcs())
                                DisconnectSource(s);
                        }
                    }, pkt.TypeInfo());
            }

            if (sources_.empty()) EndSession();
        }

        void AudioSession::DisconnectSource(uint32_t ssrc)
        {
            auto it = sources_.find(ssrc);
            if (it == sources_.end()) return;

            auto msg = FrontendComm::JsonMessageBuilder::Disconnected(it->second->RtpEndpoint(), ctx_.id);
            sources_.erase(it);
            FrontendComm::FrontendBridge::Instance().Send(msg);
        }

        void AudioSession::EndSession()
        {
            is_active_ = false;
            auto msg = FrontendComm::JsonMessageBuilder::SessionEnd(ctx_.id);
            FrontendComm::FrontendBridge::Instance().Send(msg);
        }

    } 
} 
