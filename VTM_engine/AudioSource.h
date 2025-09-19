#ifndef AUDIO_SOURCE_H
#define AUDIO_SOURCE_H

#include <iostream>
#include <memory>
#include "RulesConfig.h"
#include <string>
#include "Rtp.h"
#include "RtcpCompoundPacket.h"
#include <chrono>
#include "JitterBuffer.h"
#include "Translator.h"
#include <boost/uuid/uuid.hpp>
#include "Monitor.h"
#include <boost/asio/awaitable.hpp>
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/detached.hpp>
#include <boost/asio/use_awaitable.hpp>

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

			AudioSource(const Config::RulesManager::SourceConfig& config, boost::asio::io_context& io_context, boost::uuids::uuid id, const std::shared_ptr<AudioTranscoding::Translator>& translator, const Endpoints& endpoints);
			~AudioSource() noexcept;
			void handle_rtp_packet(std::shared_ptr<std::vector<uint8_t>> buffer, std::unique_ptr<PacketParser::RtpPacket> rtp_obj);
			void handle_rtcp_packet(std::shared_ptr<std::vector<uint8_t>> buffer, const PacketParser::RtcpCompoundPacket& compound);
			void setup_ssrc(uint32_t ssrc);
			const boost::asio::ip::udp::endpoint& rtp_endpoint() const noexcept { return endpoints_.rtp; }
			const boost::asio::ip::udp::endpoint& rtcp_endpoint() const noexcept { return endpoints_.rtcp; }

		private:
			void initialize_rtp_tracking(const PacketParser::RtpPacket& packet);
			boost::asio::awaitable<void> playout_loop();

			const Endpoints endpoints_;
			SequenceTracking sequence_tracking_;
			std::string codec_;
			PacketHandler::JitterBuffer jitter_buffer_;
			boost::asio::steady_timer playout_timer_;
			std::shared_ptr<AudioTranscoding::Translator> translator_;
			const boost::uuids::uuid session_id_;
			QoS::Monitor stream_monitor_;
		};
	}
}

#endif // !AUDIO_SOURCE_H