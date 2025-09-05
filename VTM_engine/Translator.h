#ifndef TRANSLATOR_H
#define TRANSLATOR_H

#include <variant>
#include "AlawTranscoder.h"
#include "SpeexTranscoder.h"
#include "OpusTranscoder.h"
#include "UlawTranscoder.h"
#include "RulesConfig.h"
#include "Rtp.h"
#include "RtcpCompoundPacket.h"
#include "AudioSender.h"
#include "Endpoints.h"
#include <boost/uuid/uuid.hpp>


namespace VTM
{
    namespace AudioTranscoding
    {
        using CodecVariant = std::variant<std::monostate, AlawTranscoder, SpeexTranscoder, OpusTranscoder, UlawTranscoder>;

        class Translator
        {
        public:
            struct TxCounters
            {
                uint64_t bytes_sent = 0;
                uint64_t packets_sent = 0;
            };
            struct SessionTxCounters
            {
                TxCounters A, B;
            };

            Translator(const std::pair<RulesManager::SourceConfig, RulesManager::SourceConfig>& config_pair, const AudioRelay::SessionEndpoints& endpoints, boost::uuids::uuid id);
            ~Translator() noexcept = default;

            void transcode(std::shared_ptr<std::vector<uint8_t>> packet, std::unique_ptr<PacketParser::RtpPacket> rtp_obj, const boost::asio::ip::udp::endpoint& from_endpoint);
            void update_and_forward_rtcp(std::shared_ptr<std::vector<uint8_t>> rtcp_packet, const PacketParser::RtcpCompoundPacket& rtcp_obj, const boost::asio::ip::udp::endpoint& from);

            static void set_sender(AudioRelay::AudioSender* send);

        private:
            static CodecVariant make_transcoder_for(const RulesManager::SourceConfig& config);
            void transcode_and_forward(std::vector<uint8_t>& packet, std::unique_ptr<PacketParser::RtpPacket> rtp, CodecVariant& from_codec, CodecVariant& to_codec, TxCounters& counters);
            void update_payload_type(std::vector<uint8_t>& packet, uint8_t payload_type, uint8_t marker) noexcept;
            static void send_rtp(std::shared_ptr<std::vector<uint8_t>> packet, const boost::asio::ip::udp::endpoint& target);
            static void send_rtcp(std::shared_ptr<std::vector<uint8_t>> packet, const boost::asio::ip::udp::endpoint& target);

            CodecVariant codec_a_to_b_ = std::monostate{};
            CodecVariant codec_b_to_a_ = std::monostate{};
            const AudioRelay::SessionEndpoints session_endpoints_;
            SessionTxCounters tx_counters_;
            std::vector<int16_t> pcm_buffer_a_to_b_;
            std::vector<int16_t> pcm_buffer_b_to_a_;
            static AudioRelay::AudioSender* sender_;
            const boost::uuids::uuid session_id_;
            bool transcoding_enabled_ = true;
        };
    } 
} 

#endif // TRANSLATOR_H
