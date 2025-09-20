#include "AudioSource.h"
#include "RtpUtilities.h"
#include "Logger.h"
#include <boost/uuid/uuid_io.hpp>
#include "JsonMessageBuilder.h"
#include "FrontendBridge.h"
#include "Typedefs.h"

namespace VTM
{
	namespace AudioRelay
	{
		AudioSource::AudioSource(const Config::RulesManager::SourceConfig& config, boost::asio::io_context& io_context, boost::uuids::uuid id, const std::shared_ptr<AudioTranscoding::Translator>& translator, const Endpoints& endpoints)
			:endpoints_(endpoints), codec_(config.codec), playout_timer_(io_context),
			translator_(translator), session_id_(id), stream_monitor_(session_id_, endpoints_)
		{
			//net::co_spawn(io_context, playout_loop(), net::detached);
		}

		AudioSource::~AudioSource() noexcept
		{
			playout_timer_.cancel();
		}

		void AudioSource::handle_rtp_packet(std::shared_ptr<std::vector<uint8_t>> buffer, std::unique_ptr<PacketParser::RtpPacket> rtp_obj)
		{
			if (stream_monitor_.packets_received() == 0)
			{
				initialize_rtp_tracking(*rtp_obj);
			}
			else
			{
				const uint16_t sequence_number = rtp_obj->sequence_number();
				if (PacketHandler::RtpUtilities::is_sequence_number_newer(sequence_number, sequence_tracking_.last_seen))
				{
					if (PacketHandler::RtpUtilities::is_wrap_around(sequence_number, sequence_tracking_.last_seen))
					{
						sequence_tracking_.wrap_cycles++;
					}
				}

				LOG_DEBUG(std::format("Processed RTP packet: {}", sequence_number));
			}

			stream_monitor_.update_receive_stats(buffer->size());
			//jitter_buffer_.push(buffer, std::move(rtp_obj));
			translator_->transcode(buffer, std::move(rtp_obj), endpoints_.rtp);
		}

		void AudioSource::handle_rtcp_packet(std::shared_ptr<std::vector<uint8_t>> buffer, const PacketParser::RtcpCompoundPacket& compound)
		{
			const auto& packets = compound.compound_packet();

			for (const auto& packet : packets)
			{
				switch (packet.type())
				{
				case PacketParser::RtcpPacket::RtcpType::SR: stream_monitor_.handle_sr_packets(packet); break;
				case PacketParser::RtcpPacket::RtcpType::RR: stream_monitor_.handle_rr_packets(packet); break;
				case PacketParser::RtcpPacket::RtcpType::SDES: stream_monitor_.handle_sdes_packets(packet); break;
				}
			}

			translator_->update_and_forward_rtcp(std::move(buffer), compound, endpoints_.rtcp);
		}

		net::awaitable<void> AudioSource::playout_loop()
		{
			constexpr std::chrono::milliseconds kTickInterval{ 20 };
			constexpr uint32_t kFrameTs = 160;

			while (true)
			{
				playout_timer_.expires_after(kTickInterval);

				boost::system::error_code error;
				co_await playout_timer_.async_wait(net::redirect_error(net::use_awaitable, error));

				if (error)
				{
					if (error == net::error::operation_aborted)
					{
						co_return;
					}

					LOG_ERROR(std::format("Consumer timer error: {}", error.message()));
					continue; 
				}

				std::shared_ptr<std::vector<uint8_t>> out;
				std::unique_ptr<PacketParser::RtpPacket> rtp;

				if (auto packet_opt = jitter_buffer_.pop(kFrameTs))
				{
					out = std::move(packet_opt->data);
					rtp = std::move(packet_opt->rtp_obj);
				}

				translator_->transcode(out, std::move(rtp), endpoints_.rtp);
				jitter_buffer_.advance_time();
			}
		}

		void AudioSource::initialize_rtp_tracking(const PacketParser::RtpPacket& packet)
		{
			sequence_tracking_.base = sequence_tracking_.last_seen = packet.sequence_number();
			const uint32_t ssrc = packet.ssrc();
			setup_ssrc(ssrc);

			LOG_INFO(std::format("Initialized RTP source with base sequence: {}", sequence_tracking_.base));
		}

		void AudioSource::setup_ssrc(uint32_t ssrc) 
		{
			stream_monitor_.set_ssrc(ssrc);
			jitter_buffer_.set_concealer(ssrc, codec_);
		}
	}
}