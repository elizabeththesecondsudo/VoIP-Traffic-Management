#include "Translator.h"
#include "Logger.h"
#include "PacketProtocol.h"
#include "Typedefs.h"
#include "RtpPacketEditor.h"
#include "RtcpPacketEditor.h"

namespace VTM
{
    namespace AudioTranscoding
    {
        AudioRelay::AudioSender* Translator::sender_ = nullptr;

        Translator::Translator(AudioRelay::SessionContext& ctx)
            : session_ctx_(ctx), transcoding_enabled_(ctx.config.first.codec != ctx.config.second.codec),
            codec_a_to_b_(
                ctx.config.first.codec == ctx.config.second.codec ? CodecVariant{ std::monostate{} } : CodecFactory::Create(GetCodecInfo(ctx.config.first.codec).payload_type)),
            codec_b_to_a_(
                ctx.config.first.codec == ctx.config.second.codec ? CodecVariant{ std::monostate{} } : CodecFactory::Create(GetCodecInfo(ctx.config.second.codec).payload_type))
        {
            if (!transcoding_enabled_)
            {
                LOG_DEBUG("Transcoding disabled: both sides use the same codec.");
            }
        }

        void Translator::Transcode(std::shared_ptr<std::vector<uint8_t>> packet, std::unique_ptr<PacketParser::RtpPacket> rtp_obj, const udp::endpoint& from_endpoint)
        {
            if (from_endpoint == session_ctx_.endpoints.A.rtp)
            {
                LOG_DEBUG("Received RTP from A. Packet size: {}", packet->size());

                if (transcoding_enabled_)
                {
                    LOG_DEBUG("Transcoding from A to B...");
                    TranscodeAndForward(*packet, std::move(rtp_obj), codec_a_to_b_, codec_b_to_a_, stats_a_);
                }
                else
                {
                    LOG_DEBUG("Transcoding is inactive. Forwarding without processing.");
                }

                SendRtcp(packet, session_ctx_.endpoints.B.rtp);
            }
            else if (from_endpoint == session_ctx_.endpoints.B.rtp)
            {
                LOG_DEBUG("Received RTP from B. Packet size: {}", packet->size());

                if (transcoding_enabled_)
                {
                    LOG_DEBUG("Transcoding from B to A...");
                    TranscodeAndForward(*packet, std::move(rtp_obj), codec_b_to_a_, codec_a_to_b_, stats_b_);
                }
                else
                {
                    LOG_DEBUG("Transcoding is inactive. Forwarding without processing.");
                }

                SendRtcp(packet, session_ctx_.endpoints.A.rtp);
            }
            else
            {
                LOG_WARNING("Unknown RTP source. Ignoring packet.");
            }
        }

        void Translator::UpdateAndForwardRtcp(std::shared_ptr<std::vector<uint8_t>> rtcp_packet, const PacketParser::RtcpCompoundPacket& rtcp_obj, const udp::endpoint& from)
        {
            if (from == session_ctx_.endpoints.A.rtcp)
            {
                if (transcoding_enabled_)
                {
                    PacketHandler::RtcpPacketEditor::UpdateSenderReport(*rtcp_packet, rtcp_obj, stats_a_);
                }

                SendRtcp(rtcp_packet, session_ctx_.endpoints.B.rtcp);
                return;
            }

            if (from == session_ctx_.endpoints.B.rtcp)
            {
                if (transcoding_enabled_)
                {
                    PacketHandler::RtcpPacketEditor::UpdateSenderReport(*rtcp_packet, rtcp_obj, stats_b_);
                }

                SendRtcp(rtcp_packet, session_ctx_.endpoints.A.rtcp);
                return;
            }

            LOG_WARNING("Received RTCP from unknown endpoint, dropping packet.");
        }

        void Translator::SetSender(AudioRelay::AudioSender* send)
        {
            sender_ = send;
            LOG_DEBUG("AudioSender set in Translator.");
        }

        void Translator::TranscodeAndForward(std::vector<uint8_t>& packet, std::unique_ptr<PacketParser::RtpPacket> rtp, CodecVariant& from_codec, CodecVariant& to_codec, Qos::TxStatistics& stats)
        {
            std::vector<int16_t> pcm_buffer;
            auto payload_span = rtp->Payload();
            std::vector<uint8_t> raw_payload(payload_span.begin(), payload_span.end());

            std::visit([&](auto& from) 
            {
                using T = std::decay_t<decltype(from)>;
                if constexpr (!std::is_same_v<T, std::monostate>) 
                    from.Decode(raw_payload, pcm_buffer);
            }, from_codec);

            std::visit([&](auto& to)
            {
                using T = std::decay_t<decltype(to)>;
                if constexpr (!std::is_same_v<T, std::monostate>) 
                    to.Encode(raw_payload, pcm_buffer);
            }, to_codec);

            const CodecInfo* info = std::visit([](auto& to) -> const CodecInfo*
            {
               using T = std::decay_t<decltype(to)>;
               if constexpr (!std::is_same_v<T, std::monostate>) return &to.GetInfo();
               else return nullptr;
            }, to_codec);
            if (!info)
            {
                return;
            }
            const uint8_t new_payload_type = static_cast<uint8_t>(info->payload_type);

            PacketHandler::RtpPacketEditor::ReplacePayload(packet, *rtp, raw_payload);
            PacketHandler::RtpPacketEditor::UpdatePayloadType(packet, new_payload_type, rtp->Header().marker);

            stats.OnPacketSent(packet.size());
            LOG_DEBUG("Packet transcoded. New payload size: {}\tNew payload type: {}", raw_payload.size(), new_payload_type);
        }

        void Translator::SendRtp(std::shared_ptr<std::vector<uint8_t>> packet, const udp::endpoint& target)
        {
            LOG_DEBUG("Sending RTP packet. Size: {}", packet->size());
            if (sender_)
            {
                sender_->SendPacket(AudioRelay::PacketProtocol::Rtp, packet, target);
            }
        }

        void Translator::SendRtcp(std::shared_ptr<std::vector<uint8_t>> packet, const udp::endpoint& target)
        {
            LOG_DEBUG("Sending RTCP packet. Size: {}", packet->size());
            if (sender_)
            {
                sender_->SendPacket(AudioRelay::PacketProtocol::Rtcp, packet, target);
            }
        }
    } 
} 
