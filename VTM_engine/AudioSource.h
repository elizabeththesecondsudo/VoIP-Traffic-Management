#ifndef AUDIO_SOURCE_H
#define AUDIO_SOURCE_H
#include <iostream>
#include <memory>
#include "RulesConfig.h"
#include <string>
#include "Rtp.h"
#include "Rtcp.h"
#include <chrono>
#include "JitterBuffer.h"
#include "Translator.h"
#include <boost/uuid/uuid.hpp>
#include "Monitor.h"

namespace VTM
{
	namespace AudioRelay
	{
		class AudioSource 
		{
		public:
			struct SequenceTracking
			{
				uint16_t base = 0;
				uint16_t last_seen = 0;
				uint32_t wrap_cycles = 0;
			};

			AudioSource(const RulesManager::SourceConfig&, 
				boost::asio::io_context&, 
				const boost::uuids::uuid&,
				const std::shared_ptr<AudioTranscoding::Translator>&,
				const Endpoints&);
			~AudioSource();

			void get_rtp_stream(std::shared_ptr<std::vector<uint8_t>>, std::shared_ptr<PacketParser::RtpPacket>);
			void get_rtcp_stream(std::shared_ptr<std::vector<uint8_t>>, const PacketParser::RtcpCompoundPacket&);

			void set_ssrc(uint32_t);

			const udp::endpoint rtp_endpoint() const { return m_endpoints.rtp; }
			const udp::endpoint rtcp_endpoint() const { return m_endpoints.rtcp; }

		private:
			void initialize(const PacketParser::RtpPacket&);
			void schedule_playout_timer();

			const Endpoints m_endpoints;
			SequenceTracking m_sequenceTracking;
			std::string m_codec;
			packetHandler::JitterBuffer m_jitterBuffer;
			boost::asio::steady_timer m_consumerTimer;
			std::shared_ptr<AudioTranscoding::Translator> m_translator;
			const boost::uuids::uuid m_belongToSession;
			size_t m_warmupCount = 0;
			QoS::Monitor m_monitor;
		};
	}
}

#endif // !AUDIO_SOURCE_H


