#ifndef TRANSLATOR_H
#define TRANSLATOR_H

#include "RulesConfig.h"
#include "Rtp.h"
#include "RtcpCompoundPacket.h"
#include "AudioSender.h"
#include "Endpoints.h"
#include "CodecFactory.h"
#include "TxStatistics.h"
#include <boost/uuid/uuid.hpp>

namespace VTM
{
    namespace AudioTranscoding
    {
        class Translator
        {
        public:
            // === Lifecycle ===
            Translator(const std::pair<Config::RulesManager::SourceConfig, Config::RulesManager::SourceConfig>& config_pair, const AudioRelay::SessionEndpoints& endpoints, boost::uuids::uuid id);
            ~Translator() noexcept = default;

        public:
            // === Public API ===
            void Transcode(std::shared_ptr<std::vector<uint8_t>> packet, std::unique_ptr<PacketParser::RtpPacket> rtp_obj, const boost::asio::ip::udp::endpoint& from_endpoint);
            void UpdateAndForwardRtcp(std::shared_ptr<std::vector<uint8_t>> rtcp_packet, const PacketParser::RtcpCompoundPacket& rtcp_obj, const boost::asio::ip::udp::endpoint& from);
            static void SetSender(AudioRelay::AudioSender* sender);

        private:
            // === Internal Logic ===
            void TranscodeAndForward(std::vector<uint8_t>& packet, std::unique_ptr<PacketParser::RtpPacket> rtp, CodecVariant& from_codec, CodecVariant& to_codec, Qos::TxStatistics& stats);
            static void SendRtp(std::shared_ptr<std::vector<uint8_t>> packet, const boost::asio::ip::udp::endpoint& target);
            static void SendRtcp(std::shared_ptr<std::vector<uint8_t>> packet, const boost::asio::ip::udp::endpoint& target);

        private:
            // === Internal State ===
            CodecVariant codec_a_to_b_;
            CodecVariant codec_b_to_a_;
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
