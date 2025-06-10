#ifndef TRANSLATOR_H
#define TRANSLATOR_H
#include <variant>
#include "G711Transcoder.h"
#include "SpeexTranscoder.h"
#include "RulesConfig.h"
#include "Rtp.h"
#include "Rtcp.h"
#include "AudioSender.h"
#include "Endpoints.h"
#include <boost/uuid/uuid.hpp>


namespace VTM
{
    namespace AudioTranscoding
    {
        class Translator
        {
        public:
            struct SourceNetworking
            {
                uint64_t bytes_sent = 0;
                uint64_t packets_sent = 0;
            };
            struct SessionNetworking
            {
                SourceNetworking A, B;
            };

            using CodecVariant = std::variant<G711Transcoder, SpeexTranscoder>;
            using SourceConfigPair = std::pair<RulesManager::SourceConfig, RulesManager::SourceConfig>;

            Translator(const SourceConfigPair&, const AudioRelay::SessionEndpoints&, const boost::uuids::uuid&);
            ~Translator() = default;
            void transcode(std::shared_ptr<std::vector<uint8_t>>, std::shared_ptr<PacketParser::RtpPacket>, const udp::endpoint&);
            void update_rtcp_compound(std::shared_ptr<std::vector<uint8_t>>, const PacketParser::RtcpCompoundPacket&, const udp::endpoint&);

            static void set_sender(AudioRelay::AudioSender*);

        private:
            CodecVariant create_transcoder(const RulesManager::SourceConfig&);
            void transcode_packet(std::vector<uint8_t>&, const std::shared_ptr<PacketParser::RtpPacket>&, 
                CodecVariant&, CodecVariant&, SourceNetworking&);
            void update_payload_type(std::vector<uint8_t>&, uint8_t, uint8_t);
            static void send_rtp(std::shared_ptr<std::vector<uint8_t>>, const udp::endpoint&, int);
            static void send_rtcp(std::shared_ptr<std::vector<uint8_t>>, const udp::endpoint&, int);

            CodecVariant m_codecA;
            CodecVariant m_codecB;
            const AudioRelay::SessionEndpoints m_sessionEndpoints;
            SessionNetworking m_sessionNetworking;
            std::vector<int16_t> m_pcmBufferAToB;
            std::vector<int16_t> m_pcmBufferBToA;
            static AudioRelay::AudioSender* s_sender;
            const boost::uuids::uuid m_belongToSession;
            bool m_isActive = true;
        };
    } 
} 

#endif // TRANSLATOR_H
