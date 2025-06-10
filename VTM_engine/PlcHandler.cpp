#include "PlcHandler.h"
#include "SpeexTranscoder.h"
#include "G711Transcoder.h"

namespace VTM
{
	namespace packetHandler
	{
		PlcHandler::PlcHandler(uint32_t ssrc, std::string_view codec) 
		{
			m_header.version = PacketParser::RtpPacket::RTP_VERSION;
			m_header.padding = 0;
			m_header.extension = 0;
			m_header.csrccount = 0;
			m_header.marker = 0;
			m_header.sequencenumber = 0;
			m_header.timestamp = 0;
			m_header.ssrc = ssrc;

			make_codec_parameters(codec);
		}

		std::shared_ptr<std::vector<uint8_t>> PlcHandler::get_packet(uint16_t sequence_number, uint32_t timestamp, uint32_t samples)
		{
			size_t payload_size = calculate_payload_size(samples);

			m_header.sequencenumber = sequence_number;
			m_header.timestamp = timestamp;

			auto packet_ptr = std::make_shared<std::vector<uint8_t>>();
			std::vector<uint8_t>& packet = *packet_ptr;
			packet.reserve(PacketParser::RtpPacket::RTP_BASIC_HEADER_SIZE + payload_size);

            uint8_t byte0 = (m_header.version << 6) | (m_header.padding << 5) | (m_header.extension << 4) | (m_header.csrccount & 0x0F);
            packet.push_back(byte0);

            uint8_t byte1 = (m_header.marker << 7) | (m_header.payloadtype & 0x7F);
            packet.push_back(byte1);

            packet.push_back(static_cast<uint8_t>(m_header.sequencenumber >> 8));
            packet.push_back(static_cast<uint8_t>(m_header.sequencenumber & 0xFF));

            packet.push_back(static_cast<uint8_t>(m_header.timestamp >> 24));
            packet.push_back(static_cast<uint8_t>((m_header.timestamp >> 16) & 0xFF));
            packet.push_back(static_cast<uint8_t>((m_header.timestamp >> 8) & 0xFF));
            packet.push_back(static_cast<uint8_t>(m_header.timestamp & 0xFF));

            packet.push_back(static_cast<uint8_t>(m_header.ssrc >> 24));
            packet.push_back(static_cast<uint8_t>((m_header.ssrc >> 16) & 0xFF));
            packet.push_back(static_cast<uint8_t>((m_header.ssrc >> 8) & 0xFF));
            packet.push_back(static_cast<uint8_t>(m_header.ssrc & 0xFF));

            packet.insert(packet.end(), payload_size, 0);

			return packet_ptr;
		}

		void PlcHandler::set_ssrc(uint32_t ssrc)
		{
			m_header.ssrc = ssrc;
		}

		size_t PlcHandler::calculate_payload_size(uint32_t samples) const
		{
			int conversion_factor = m_samplingRate / 1000;
			int payload_in_ms = samples / conversion_factor;
			size_t bits = (m_bitrate * static_cast<size_t>(payload_in_ms)) / 1000;
			size_t bytes = bits / 8;
			return bytes;
		}

		void PlcHandler::make_codec_parameters(std::string_view codec)
		{
			std::cout << "Codec: " << codec;

			if (codec == "G711_alaw")
			{
				m_bitrate = AudioTranscoding::G711Transcoder::get_bitrate();
				m_samplingRate = AudioTranscoding::G711Transcoder::get_sampling_rate();
				m_header.payloadtype = AudioTranscoding::G711Transcoder::get_payload_type();
			}
			else if (codec == "Speex")
			{
				m_bitrate = AudioTranscoding::SpeexTranscoder::get_bitrate();
				m_samplingRate = AudioTranscoding::SpeexTranscoder::get_sampling_rate();
				m_header.payloadtype = AudioTranscoding::SpeexTranscoder::get_payload_type();
			}
		}

		std::ostream& operator<<(std::ostream& os, const PlcHandler& plc)
		{
			os << "PlcHandler {"
				<< " SSRC: " << plc.m_header.ssrc
				<< ", Bitrate: " << plc.m_bitrate << " bps"
				<< ", Sampling Rate: " << plc.m_samplingRate << " Hz"
				<< " }";
			return os;
		}
	}
}