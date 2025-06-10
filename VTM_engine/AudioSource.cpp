#include "AudioSource.h"
#include "SpeexTranscoder.h"
#include "G711Transcoder.h"
#include "RtpUtilities.h"
#include "Logger.h"
#include <boost/uuid/uuid_io.hpp>
#include "JsonMessageBuilder.h"
#include "FrontendBridge.h"

namespace VTM
{
	namespace AudioRelay
	{
		AudioSource::AudioSource(const RulesManager::SourceConfig& config, boost::asio::io_context& io_context, 
			const boost::uuids::uuid& id, const std::shared_ptr<AudioTranscoding::Translator>& translator, const Endpoints& endpoints)
			:m_endpoints(endpoints), m_codec(config.codec), m_jitterBuffer(), m_consumerTimer(io_context), 
			m_translator(translator), m_belongToSession(id), m_monitor(m_belongToSession, m_endpoints)
		{
			schedule_playout_timer();
		}

		AudioSource::~AudioSource()
		{
			m_consumerTimer.cancel();
		}

		void AudioSource::get_rtp_stream(std::shared_ptr<std::vector<uint8_t>> buffer, std::shared_ptr<PacketParser::RtpPacket> rtp_obj)
		{
			if (m_monitor.packets_received() == 0)
			{
				initialize(*rtp_obj);
			}
			else
			{
				uint16_t sequence_number = rtp_obj->sequence_number();
				if (packetHandler::RtpUtilities::is_sequence_number_newer(sequence_number, m_sequenceTracking.last_seen))
				{
					if (packetHandler::RtpUtilities::is_wrap_around(sequence_number, m_sequenceTracking.last_seen))
					{
						m_sequenceTracking.wrap_cycles++;
					}
				}

				LOG_DEBUG("Processed RTP packet: " + std::to_string(sequence_number));
			}

			m_monitor.update_receive_stats(buffer->size());
			//m_translator->transcode(buffer, rtp_obj, m_endpoints.rtp);
			m_jitterBuffer.push(std::move(buffer), std::move(rtp_obj));
		}

		void AudioSource::get_rtcp_stream(std::shared_ptr<std::vector<uint8_t>> buffer, const PacketParser::RtcpCompoundPacket& compound)
		{
			const auto& packets = compound.get_compound();
			uint32_t jitter_ticks;
			for (const auto& packet : packets)
			{
				switch (packet.type())
				{
				case PacketParser::RtcpPacket::SR:
					m_monitor.handle_sr_packets(packet);
					break;
				case PacketParser::RtcpPacket::RR:
					m_monitor.handle_rr_packets(packet);
					break;
				case PacketParser::RtcpPacket::SDES:
					m_monitor.handle_sdes_packets(packet);
					break;
				}
			}

			m_translator->update_rtcp_compound(buffer, compound, m_endpoints.rtcp);
		}

		void AudioSource::schedule_playout_timer()
		{
			using namespace std::chrono_literals;
			static constexpr auto TICK_INTERVAL = 20ms;
			static constexpr uint32_t FRAME_TS = 512;  

			m_consumerTimer.expires_after(TICK_INTERVAL);
			m_consumerTimer.async_wait(
				[this](const boost::system::error_code& ec)
				{
					if (ec == boost::asio::error::operation_aborted) return;
					if (ec)
					{
						LOG_ERROR("Consumer timer error: " + ec.message());
						schedule_playout_timer();
					}

					packetHandler::JitterBuffer::JitterBufferPacket pkt;
					std::shared_ptr<std::vector<uint8_t>> out = nullptr;
					auto status = m_jitterBuffer.pop(pkt, FRAME_TS);

					switch (status)
					{
					case VTM::packetHandler::JitterBuffer::JITTER_BUFFER_MISSING:
					case VTM::packetHandler::JitterBuffer::JITTER_BUFFER_INSERTION:
					case VTM::packetHandler::JitterBuffer::JITTER_BUFFER_OK:
						out = std::move(pkt.data);
						break;
					}

					if (out && m_translator && pkt.rtp_obj)
					{
						m_translator->transcode(out, pkt.rtp_obj, m_endpoints.rtp);
					}

					m_jitterBuffer.advance_time();

					schedule_playout_timer();
				});
		}


		void AudioSource::initialize(const PacketParser::RtpPacket& packet)
		{
			m_sequenceTracking.base = m_sequenceTracking.last_seen = packet.sequence_number();
			uint32_t ssrc = packet.ssrc();
			set_ssrc(ssrc);

			LOG_INFO("Initialized RTP source with base sequence: " + std::to_string(m_sequenceTracking.base));
		}

		void AudioSource::set_ssrc(uint32_t ssrc)
		{
			m_monitor.set_ssrc(ssrc);
			m_jitterBuffer.set_concealer(ssrc, m_codec);
		}
	}
}