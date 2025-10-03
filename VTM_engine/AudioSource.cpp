#include <boost/asio/co_spawn.hpp>
#include <boost/asio/detached.hpp>
#include <boost/asio/use_awaitable.hpp>
#include <boost/uuid/uuid_io.hpp>
#include <chrono>
#include "AudioSource.h"
#include "RtpUtilities.h"
#include "Logger.h"
#include "JsonMessageBuilder.h"
#include "FrontendBridge.h"
#include "Typedefs.h"

namespace VTM
{
	namespace AudioRelay
	{
		AudioSource::AudioSource(const Config::RulesManager::SourceConfig& config, boost::asio::io_context& io_context, boost::uuids::uuid id, const std::shared_ptr<AudioTranscoding::Translator>& translator, const SessionEndpoints::Endpoints& endpoints)
			:endpoints_(endpoints), codec_(config.codec), playout_timer_(io_context),
			translator_(translator), session_id_(id), stream_monitor_(session_id_, endpoints_)
		{
			net::co_spawn(io_context, PlayoutLoop(), net::detached);
		}

		AudioSource::~AudioSource() noexcept
		{
			playout_timer_.cancel();
		}

		void AudioSource::HandleRtpPacket(std::shared_ptr<std::vector<uint8_t>> buffer, std::unique_ptr<PacketParser::RtpPacket> rtp_obj)
		{
			if (stream_monitor_.CommunicationStats().packets_received == 0)
			{
				InitializeRtpTracking(*rtp_obj);
			}
			else
			{
				const uint16_t sequence_number = rtp_obj->Header().sequence_number;
				if (PacketHandler::RtpUtilities::IsSequenceNumberNewer(sequence_number, sequence_tracking_.last_seen))
				{
					if (PacketHandler::RtpUtilities::IsWrapAround(sequence_number, sequence_tracking_.last_seen))
					{
						sequence_tracking_.wrap_cycles++;
					}
				}

				LOG_DEBUG(std::format("Processed RTP packet: {}", sequence_number));
			}

			stream_monitor_.UpdateReceiveStats(buffer->size());
			PacketHandler::JitterBuffer::Status status(PacketHandler::JitterBuffer::StatusCode::Ok);
			jitter_buffer_.Push(buffer, std::move(rtp_obj), status);
			if (!status)
			{
				LOG_ERROR(status.Message());
			}
			else
			{
				LOG_DEBUG(status.Message());
			}
			//translator_->transcode(buffer, std::move(rtp_obj), endpoints_.rtp);
		}

		void AudioSource::HandleRtcpPacket(std::shared_ptr<std::vector<uint8_t>> buffer, const PacketParser::RtcpCompoundPacket& compound)
		{
			const auto& packets = compound.CompoundPacket();

			for (const auto& packet : packets)
			{
				std::visit([this](const auto& pkt)
					{
						using T = std::decay_t<decltype(pkt)>;
						if constexpr (std::is_same_v<T, PacketParser::RtcpSenderReport>)
						{
							stream_monitor_.HandleSenderReport(pkt);
						}
						else if constexpr (std::is_same_v<T, PacketParser::RtcpReceptionReport>)
						{
							stream_monitor_.HandleReceptionReport(pkt);
						}
						else if constexpr (std::is_same_v<T, PacketParser::RtcpSourceDescription>)
						{
							stream_monitor_.HandleSourceDescription(pkt);
						}
					}, packet.TypeInfo());
			}

			translator_->UpdateAndForwardRtcp(std::move(buffer), compound, endpoints_.rtcp);
		}

		void AudioSource::SetupSsrc(uint32_t ssrc)
		{
			stream_monitor_.SetSsrc(ssrc);
			jitter_buffer_.SetConcealer(ssrc, codec_);
		}

		void AudioSource::InitializeRtpTracking(const PacketParser::RtpPacket& packet)
		{
			sequence_tracking_.base = sequence_tracking_.last_seen = packet.Header().sequence_number;
			const uint32_t ssrc = packet.Header().ssrc;
			SetupSsrc(ssrc);

			LOG_INFO(std::format("Initialized RTP source with base sequence: {}", sequence_tracking_.base));
		}

		net::awaitable<void> AudioSource::PlayoutLoop()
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

				PacketHandler::JitterBuffer::Status status(PacketHandler::JitterBuffer::StatusCode::Ok);
				if (auto packet_opt = jitter_buffer_.Pop(kFrameTs, status))
				{
					out = std::move(packet_opt->data);
					rtp = std::move(packet_opt->rtp_obj);
				}

				if (!status) 
				{
					LOG_WARNING(status.Message());
				}

				translator_->Transcode(out, std::move(rtp), endpoints_.rtp);

				status = PacketHandler::JitterBuffer::StatusCode::Ok;
				jitter_buffer_.AdvanceTime(status);
				if (!status)
				{
					LOG_WARNING(status.Message());
				}
			}
		}
	}
}