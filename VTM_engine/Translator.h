#ifndef TRANSLATOR_H
#define TRANSLATOR_H

#include "RulesConfig.h"
#include "Rtp.h"
#include "RtcpCompoundPacket.h"
#include "AudioSender.h"
#include "Endpoints.h"
#include <boost/uuid/uuid.hpp>
#include "CodecFactory.h"
#include "TxStatistics.h"

namespace VTM
{
    namespace AudioTranscoding
    {
        class Translator
        {
        public:
            Translator(const std::pair<Config::RulesManager::SourceConfig, Config::RulesManager::SourceConfig>& config_pair, const AudioRelay::SessionEndpoints& endpoints, boost::uuids::uuid id);
            ~Translator() noexcept = default;
            void transcode(std::shared_ptr<std::vector<uint8_t>> packet, std::unique_ptr<PacketParser::RtpPacket> rtp_obj, const boost::asio::ip::udp::endpoint& from_endpoint);
            void update_and_forward_rtcp(std::shared_ptr<std::vector<uint8_t>> rtcp_packet, const PacketParser::RtcpCompoundPacket& rtcp_obj, const boost::asio::ip::udp::endpoint& from);
            static void set_sender(AudioRelay::AudioSender* send);

        private:
            void transcode_and_forward(std::vector<uint8_t>& packet, std::unique_ptr<PacketParser::RtpPacket> rtp, CodecVariant& from_codec, CodecVariant& to_codec, Qos::TxStatistics& stats);
            static void send_rtp(std::shared_ptr<std::vector<uint8_t>> packet, const boost::asio::ip::udp::endpoint& target);
            static void send_rtcp(std::shared_ptr<std::vector<uint8_t>> packet, const boost::asio::ip::udp::endpoint& target);

            CodecVariant codec_a_to_b_ = std::monostate{};
            CodecVariant codec_b_to_a_ = std::monostate{};
            const AudioRelay::SessionEndpoints session_endpoints_;
            Qos::TxStatistics stats_a_;
            Qos::TxStatistics stats_b_;
            static AudioRelay::AudioSender* sender_;
            const boost::uuids::uuid session_id_;
            bool transcoding_enabled_ = true;
        };
    } 
} 

#endif // TRANSLATOR_H
