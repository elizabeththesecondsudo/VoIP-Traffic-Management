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

        Translator::Translator(const SourceConfigPair& config_pair, const AudioRelay::SessionEndpoints& endpoints, boost::uuids::uuid id)
            : session_endpoints_(endpoints), session_id_(id), transcoding_enabled_(config_pair.first.codec != config_pair.second.codec),
            codec_a_to_b_(
                config_pair.first.codec == config_pair.second.codec ? CodecVariant{ std::monostate{} } : CodecFactory::create(codec_from_string(config_pair.first.codec))),
            codec_b_to_a_(
                config_pair.first.codec == config_pair.second.codec ? CodecVariant{ std::monostate{} } : CodecFactory::create(codec_from_string(config_pair.second.codec)))
        {
            if (!transcoding_enabled_)
            {
                LOG_DEBUG("Transcoding disabled: both sides use the same codec.");
            }
        }

        void Translator::transcode(std::shared_ptr<std::vector<uint8_t>> packet, std::unique_ptr<PacketParser::RtpPacket> rtp_obj, const udp::endpoint& from_endpoint)
        {
            if (from_endpoint == session_endpoints_.A.rtp)
            {
                LOG_DEBUG(std::format("Received RTP from A. Packet size: {}", packet->size()));

                if (transcoding_enabled_)
                {
                    LOG_DEBUG("Transcoding from A to B...");
                    transcode_and_forward(*packet, std::move(rtp_obj), codec_a_to_b_, codec_b_to_a_, stats_a_);
                }
                else
                {
                    LOG_DEBUG("Transcoding is inactive. Forwarding without processing.");
                }

                send_rtp(packet, session_endpoints_.B.rtp);
            }
            else if (from_endpoint == session_endpoints_.B.rtp)
            {
                LOG_DEBUG(std::format("Received RTP from B. Packet size: {}", packet->size()));

                if (transcoding_enabled_)
                {
                    LOG_DEBUG("Transcoding from B to A...");
                    transcode_and_forward(*packet, std::move(rtp_obj), codec_b_to_a_, codec_a_to_b_, stats_b_);
                }
                else
                {
                    LOG_DEBUG("Transcoding is inactive. Forwarding without processing.");
                }

                send_rtp(packet, session_endpoints_.A.rtp);
            }
            else
            {
                LOG_WARNING("Unknown RTP source. Ignoring packet.");
            }
        }


        void Translator::transcode_and_forward(std::vector<uint8_t>& packet, std::unique_ptr<PacketParser::RtpPacket> rtp,
            CodecVariant& from_codec, CodecVariant& to_codec, Qos::TxStatistics& stats)
        {
            std::vector<int16_t> pcm_buffer;
            auto raw_payload = rtp->payload();

            std::visit([&](auto& from) 
            {
                using T = std::decay_t<decltype(from)>;
                if constexpr (!std::is_same_v<T, std::monostate>) from.decode(raw_payload, pcm_buffer);
                else LOG_WARNING("decode() called on monostate codec");
            }, from_codec);

            std::visit([&](auto& to) 
            {
                using T = std::decay_t<decltype(to)>;
                if constexpr (!std::is_same_v<T, std::monostate>) to.encode(raw_payload, pcm_buffer);
                else 
                {
                    LOG_WARNING("encode() called on monostate codec");
                    raw_payload.clear();
                }
            }, to_codec);

            const uint8_t new_payload_type = std::visit([&](auto& codec) -> uint8_t 
            {
                using T = std::decay_t<decltype(codec)>;
                if constexpr (!std::is_same_v<T, std::monostate>) return codec.payload_type();
                else 
                {
                    LOG_WARNING("payload_type() called on monostate codec");
                    return 0;
                }
            }, to_codec);

            PacketHandler::RtpPacketEditor::replace_payload(packet, *rtp, raw_payload);
            PacketHandler::RtpPacketEditor::update_payload_type(packet, new_payload_type, rtp->marker());

            stats.on_packet_sent(packet.size());
            LOG_DEBUG(std::format("Packet transcoded. New payload size: {}", raw_payload.size()));
        }

        void Translator::update_and_forward_rtcp(std::shared_ptr<std::vector<uint8_t>> rtcp_packet, const PacketParser::RtcpCompoundPacket& rtcp_obj, const udp::endpoint& from)
        {
            if (from == session_endpoints_.A.rtcp)
            {
                if (transcoding_enabled_)
                {
                    PacketHandler::RtcpPacketEditor::update_sender_report(*rtcp_packet, rtcp_obj, stats_a_);
                }

                send_rtcp(rtcp_packet, session_endpoints_.B.rtcp);
                return;
            }

            if (from == session_endpoints_.B.rtcp)
            {
                if (transcoding_enabled_)
                {
                    PacketHandler::RtcpPacketEditor::update_sender_report(*rtcp_packet, rtcp_obj, stats_b_);
                }

                send_rtcp(rtcp_packet, session_endpoints_.A.rtcp);
                return;
            }

            LOG_WARNING("Received RTCP from unknown endpoint, dropping packet.");
        }


        void Translator::send_rtp(std::shared_ptr<std::vector<uint8_t>> packet, const udp::endpoint& target)
        {
            LOG_DEBUG(std::format("Sending RTP packet. Size: {}", packet->size()));
            if (sender_)
            {
                sender_->send_packet(AudioRelay::PacketProtocol::RTP, packet, target);
            }
        }

        void Translator::send_rtcp(std::shared_ptr<std::vector<uint8_t>> packet, const udp::endpoint& target)
        {
            LOG_DEBUG(std::format("Sending RTCP packet. Size: {}", packet->size()));
            if (sender_)
            {
                sender_->send_packet(AudioRelay::PacketProtocol::RTCP, packet, target);
            }
        }

        void Translator::set_sender(AudioRelay::AudioSender* send)
        {
            sender_ = send;
            LOG_DEBUG("AudioSender set in Translator.");
        }
    } 
} 
