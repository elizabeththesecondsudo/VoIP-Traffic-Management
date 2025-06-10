#include "Translator.h"
#include "Logger.h"


namespace VTM
{
    namespace AudioTranscoding
    {
        AudioRelay::AudioSender* Translator::s_sender = nullptr;

        Translator::Translator(const SourceConfigPair& cfg_pair, const AudioRelay::SessionEndpoints& endpoints,
            const boost::uuids::uuid& id)
            :m_sessionEndpoints(endpoints), m_belongToSession(id)
        {
            const auto& cfgA = cfg_pair.first;
            const auto& cfgB = cfg_pair.second;

            if (cfgA.codec == cfgB.codec)
            {
                m_isActive = false;
                return;
            }

            m_codecA = create_transcoder(cfgA); 
            m_codecB = create_transcoder(cfgB);

            m_pcmBufferAToB.resize(cfgA.max_packet_size, 0);
            m_pcmBufferBToA.resize(cfgB.max_packet_size, 0);
        }

        Translator::CodecVariant Translator::create_transcoder(const RulesManager::SourceConfig& config)
        {
            if (config.codec == "G711_alaw")
                return G711Transcoder();
            return SpeexTranscoder();
        }

        void Translator::transcode(std::shared_ptr<std::vector<uint8_t>> packet, std::shared_ptr<PacketParser::RtpPacket> rtp_obj, const udp::endpoint& from)
        {
            if (from == m_sessionEndpoints.A.rtp)
            {
                LOG_DEBUG("Received RTP from A. Packet size: " + std::to_string(packet->size()));

                if (m_isActive)
                {
                    LOG_DEBUG("Transcoding from A to B...");
                    transcode_packet(*packet, rtp_obj, m_codecA, m_codecB, m_sessionNetworking.A);
                }
                else
                {
                    LOG_DEBUG("Transcoding is inactive. Forwarding without processing.");
                }

                send_rtp(packet, m_sessionEndpoints.B.rtp, m_sessionEndpoints.B.listening_rtp);
            }
            else if (from == m_sessionEndpoints.B.rtp)
            {
                LOG_DEBUG("Received RTP from B. Packet size: " + std::to_string(packet->size()));

                if (m_isActive)
                {
                    LOG_DEBUG("Transcoding from B to A...");
                    transcode_packet(*packet, rtp_obj, m_codecB, m_codecA, m_sessionNetworking.B);
                }
                else
                {
                    LOG_DEBUG("Transcoding is inactive. Forwarding without processing.");
                }

                send_rtp(packet, m_sessionEndpoints.A.rtp, m_sessionEndpoints.A.listening_rtp);
            }
            else
            {
                LOG_WARNING("Unknown RTP source. Ignoring packet.");
            }
        }


        void Translator::transcode_packet(std::vector<uint8_t>& packet, const std::shared_ptr<PacketParser::RtpPacket>& rtp,
            CodecVariant& from_codec, CodecVariant& to_codec, SourceNetworking& src_net)
        {
            std::vector<int16_t>& active_pcm_buffer =
                (&from_codec == &m_codecA) ? m_pcmBufferAToB : m_pcmBufferBToA;

            active_pcm_buffer.clear();

            auto start = packet.begin() + rtp->payload_offset();
            auto end = packet.end() - rtp->number_of_padding_bytes();
            std::vector<uint8_t> raw_payload(start, end);

            std::visit([&](auto& codec) { codec.decompress(raw_payload, active_pcm_buffer); }, from_codec);
            std::visit([&](auto& codec) { codec.compress(raw_payload, active_pcm_buffer); }, to_codec);
            uint8_t new_payload_type = std::visit(
                [&](auto& codec)
                {
                    return codec.get_payload_type();
                }, to_codec);

            packet.erase(start, end);
            packet.insert(start, raw_payload.begin(), raw_payload.end());

            src_net.bytes_sent += raw_payload.size();
            src_net.packets_sent++;

            update_payload_type(packet, new_payload_type, rtp->marker());
            LOG_DEBUG("Packet transcoded. New payload size: " + std::to_string(raw_payload.size()));
        }

        void Translator::update_payload_type(std::vector<uint8_t>& packet, uint8_t payload_type, uint8_t marker)
        {
            packet[1] = (marker << 7) | (payload_type & 0x7F);
            LOG_DEBUG("Updated RTP payload type to: " + std::to_string(payload_type));
        }

        void Translator::update_rtcp_compound(std::shared_ptr<std::vector<uint8_t>> rtcp_packet,
            const PacketParser::RtcpCompoundPacket& rtcp_obj, const udp::endpoint& from)
        {
            if (m_isActive)
            {
                const auto& src_net = (from == m_sessionEndpoints.A.rtp ? m_sessionNetworking.A : m_sessionNetworking.B);
                uint32_t bytes_sent = src_net.bytes_sent;
                size_t offset = 0;
                const auto& compound = rtcp_obj.get_compound();

                for (const auto& packet : compound)
                {
                    if (packet.type() == PacketParser::RtcpPacket::SR)
                    {
                        (*rtcp_packet)[offset + 24] = static_cast<uint8_t>((bytes_sent >> 24) & 0xFF);
                        (*rtcp_packet)[offset + 25] = static_cast<uint8_t>((bytes_sent >> 16) & 0xFF);
                        (*rtcp_packet)[offset + 26] = static_cast<uint8_t>((bytes_sent >> 8) & 0xFF);
                        (*rtcp_packet)[offset + 27] = static_cast<uint8_t>((bytes_sent) & 0xFF);
                    }

                    offset += packet.packet_length();
                }
            }

            if (from == m_sessionEndpoints.A.rtp)
            {
                LOG_DEBUG("Forwarding RTCP from A to B.");
                send_rtcp(rtcp_packet, m_sessionEndpoints.B.rtp, m_sessionEndpoints.B.listening_rtp);
            }
            else if (from == m_sessionEndpoints.B.rtp)
            {
                LOG_DEBUG("Forwarding RTCP from B to A.");
                send_rtcp(rtcp_packet, m_sessionEndpoints.A.rtp, m_sessionEndpoints.A.listening_rtp);
            }
        }

        void Translator::send_rtp(std::shared_ptr<std::vector<uint8_t>> packet, const udp::endpoint& target, int port)
        {
            LOG_DEBUG("Sending RTP packet. Size: " + std::to_string(packet->size()));
            if (s_sender) s_sender->handle_rtp_send(packet, target, port);
        }

        void Translator::send_rtcp(std::shared_ptr<std::vector<uint8_t>> packet, const udp::endpoint& target, int port)
        {
            LOG_DEBUG("Sending RTCP packet. Size: " + std::to_string(packet->size()));
            if (s_sender) s_sender->handle_rtcp_send(packet, target, port);
        }

        void Translator::set_sender(AudioRelay::AudioSender* snd)
        {
            s_sender = snd;
            LOG_DEBUG("AudioSender set in Translator.");
        }
    } 
} 
