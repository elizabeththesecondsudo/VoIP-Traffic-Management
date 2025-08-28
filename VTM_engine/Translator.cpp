#include "Translator.h"
#include "Logger.h"
#include "PacketProtocol.h"
#include "Typedefs.h"

namespace VTM
{
    namespace AudioTranscoding
    {
        using CodecVariant = std::variant<G711Transcoder, SpeexTranscoder>;

        AudioRelay::AudioSender* Translator::sender_ = nullptr;

        Translator::Translator(const SourceConfigPair& config_pair, const AudioRelay::SessionEndpoints& endpoints, boost::uuids::uuid id)
            :session_endpoints_(endpoints), session_id_(id)
        {
            const auto& config_a = config_pair.first;
            const auto& config_b = config_pair.second;

            if (config_a.codec == config_b.codec)
            {
                transcoding_enabled_ = false;
                return;
            }

            codec_a_to_b_ = make_transcoder_for(config_a);
            codec_b_to_a_ = make_transcoder_for(config_b);

            pcm_buffer_a_to_b_.resize(config_a.max_packet_size, 0);
            pcm_buffer_b_to_a_.resize(config_b.max_packet_size, 0);
        }

        CodecVariant Translator::make_transcoder_for(const RulesManager::SourceConfig& config)
        {
            if (config.codec == "G711_alaw") return G711Transcoder();
            else if(config.codec == "Speex") return SpeexTranscoder();
            else return {};
        }

        void Translator::transcode(std::shared_ptr<std::vector<uint8_t>> packet, std::unique_ptr<PacketParser::RtpPacket> rtp_obj, const udp::endpoint& from_endpoint)
        {
            if (from_endpoint == session_endpoints_.A.rtp)
            {
                LOG_DEBUG("Received RTP from A. Packet size: " + std::to_string(packet->size()));

                if (transcoding_enabled_)
                {
                    LOG_DEBUG("Transcoding from A to B...");
                    transcode_and_forward(*packet, std::move(rtp_obj), codec_a_to_b_, codec_b_to_a_, tx_counters_.A);
                }
                else LOG_DEBUG("Transcoding is inactive. Forwarding without processing.");

                send_rtp(packet, session_endpoints_.B.rtp);
            }
            else if (from_endpoint == session_endpoints_.B.rtp)
            {
                LOG_DEBUG("Received RTP from B. Packet size: " + std::to_string(packet->size()));

                if (transcoding_enabled_)
                {
                    LOG_DEBUG("Transcoding from B to A...");
                    transcode_and_forward(*packet, std::move(rtp_obj), codec_b_to_a_, codec_a_to_b_, tx_counters_.B);
                }
                else LOG_DEBUG("Transcoding is inactive. Forwarding without processing.");

                send_rtp(packet, session_endpoints_.A.rtp);
            }
            else LOG_WARNING("Unknown RTP source. Ignoring packet.");
        }


        void Translator::transcode_and_forward(std::vector<uint8_t>& packet, std::unique_ptr<PacketParser::RtpPacket> rtp,
            CodecVariant& from_codec, CodecVariant& to_codec, TxCounters& counters)
        {
            std::vector<int16_t>& active_pcm_buffer =
                (&from_codec == &codec_a_to_b_) ? pcm_buffer_a_to_b_ : pcm_buffer_b_to_a_;

            active_pcm_buffer.clear();

            auto start = packet.begin() + rtp->payload_offset();
            auto end = packet.end() - rtp->number_of_padding_bytes();
            std::vector<uint8_t> raw_payload(start, end);

            std::visit([&](auto& codec) -> void { codec.decode(raw_payload, active_pcm_buffer); }, from_codec);
            std::visit([&](auto& codec) -> void { codec.encode(raw_payload, active_pcm_buffer); }, to_codec);
            const uint8_t new_payload_type = std::visit([&](auto& codec) -> uint8_t { return codec.payload_type();}, to_codec);

            packet.erase(start, end);
            packet.insert(start, raw_payload.begin(), raw_payload.end());

            counters.bytes_sent += raw_payload.size();
            counters.packets_sent++;

            update_payload_type(packet, new_payload_type, rtp->marker());
            LOG_DEBUG("Packet transcoded. New payload size: " + std::to_string(raw_payload.size()));
        }

        void Translator::update_payload_type(std::vector<uint8_t>& packet, uint8_t payload_type, uint8_t marker) noexcept
        {
            packet[1] = (marker << 7) | (payload_type & 0x7F);
            LOG_DEBUG("Updated RTP payload type to: " + std::to_string(payload_type));
        }

        void Translator::update_and_forward_rtcp(std::shared_ptr<std::vector<uint8_t>> rtcp_packet, const PacketParser::RtcpCompoundPacket& rtcp_obj, const udp::endpoint& from)
        {
            if (transcoding_enabled_)
            {
                const auto& src_net = (from == session_endpoints_.A.rtp ? tx_counters_.A : tx_counters_.B);
                const uint32_t bytes_sent = src_net.bytes_sent;
                size_t offset = 0;
                const auto& compound = rtcp_obj.compound_packet();

                for (const auto& packet : compound)
                {
                    if (packet.type() == PacketParser::RtcpPacket::RtcpType::SR)
                    {
                        (*rtcp_packet)[offset + 24] = static_cast<uint8_t>((bytes_sent >> 24) & 0xFF);
                        (*rtcp_packet)[offset + 25] = static_cast<uint8_t>((bytes_sent >> 16) & 0xFF);
                        (*rtcp_packet)[offset + 26] = static_cast<uint8_t>((bytes_sent >> 8) & 0xFF);
                        (*rtcp_packet)[offset + 27] = static_cast<uint8_t>((bytes_sent) & 0xFF);
                    }

                    offset += packet.packet_length();
                }
            }

            if (from == session_endpoints_.A.rtcp)
            {
                LOG_DEBUG("Forwarding RTCP from A to B.");
                send_rtcp(rtcp_packet, session_endpoints_.B.rtp);
            }
            else if (from == session_endpoints_.B.rtp)
            {
                LOG_DEBUG("Forwarding RTCP from B to A.");
                send_rtcp(rtcp_packet, session_endpoints_.A.rtcp);
            }
        }

        void Translator::send_rtp(std::shared_ptr<std::vector<uint8_t>> packet, const udp::endpoint& target)
        {
            LOG_DEBUG("Sending RTP packet. Size: " + std::to_string(packet->size()));
            if (sender_) sender_->send_packet(AudioRelay::PacketProtocol::RTP, packet, target);
        }

        void Translator::send_rtcp(std::shared_ptr<std::vector<uint8_t>> packet, const udp::endpoint& target)
        {
            LOG_DEBUG("Sending RTCP packet. Size: " + std::to_string(packet->size()));
            if (sender_) sender_->send_packet(AudioRelay::PacketProtocol::RTCP, packet, target);
        }

        void Translator::set_sender(AudioRelay::AudioSender* send)
        {
            sender_ = send;
            LOG_DEBUG("AudioSender set in Translator.");
        }
    } 
} 
