#include "PlcHandler.h"
#include "SpeexTranscoder.h"
#include "AlawTranscoder.h"
#include "OpusTranscoder.h"
#include "UlawTranscoder.h"

namespace VTM
{
	namespace PacketHandler
	{
		PlcHandler::PlcHandler(uint32_t ssrc, std::string_view codec) 
		{
			header_.version = PacketParser::RtpPacket::kRtpVersion;
			header_.padding = 0;
			header_.extension = 0;
			header_.csrc_count = 0;
			header_.marker = 0;
			header_.sequence_number = 0;
			header_.timestamp = 0;
			header_.ssrc = ssrc;

			make_codec_parameters(codec);
		}

		std::shared_ptr<std::vector<uint8_t>> PlcHandler::get_packet(uint16_t sequence_number, uint32_t timestamp, uint32_t samples)
		{
			const size_t payload_size = calculate_payload_size(samples);

			header_.sequence_number = sequence_number;
			header_.timestamp = timestamp;

			auto packet_ptr = std::make_shared<std::vector<uint8_t>>();
			auto& packet = *packet_ptr;
			packet.reserve(PacketParser::RtpPacket::kRtpBasicHeaderSize + payload_size);

            const uint8_t byte0 = (header_.version << 6) | (header_.padding << 5) | (header_.extension << 4) | (header_.csrc_count & 0x0F);
            packet.push_back(byte0);

            const uint8_t byte1 = (header_.marker << 7) | (header_.payload_type & 0x7F);
            packet.push_back(byte1);

            packet.push_back(static_cast<uint8_t>(header_.sequence_number >> 8));
            packet.push_back(static_cast<uint8_t>(header_.sequence_number & 0xFF));

            packet.push_back(static_cast<uint8_t>(header_.timestamp >> 24));
            packet.push_back(static_cast<uint8_t>((header_.timestamp >> 16) & 0xFF));
            packet.push_back(static_cast<uint8_t>((header_.timestamp >> 8) & 0xFF));
            packet.push_back(static_cast<uint8_t>(header_.timestamp & 0xFF));

            packet.push_back(static_cast<uint8_t>(header_.ssrc >> 24));
            packet.push_back(static_cast<uint8_t>((header_.ssrc >> 16) & 0xFF));
            packet.push_back(static_cast<uint8_t>((header_.ssrc >> 8) & 0xFF));
            packet.push_back(static_cast<uint8_t>(header_.ssrc & 0xFF));

            packet.insert(packet.end(), payload_size, 0);

			return packet_ptr;
		}

		void PlcHandler::set_ssrc(uint32_t ssrc) noexcept
		{
			header_.ssrc = ssrc;
		}

		size_t PlcHandler::calculate_payload_size(uint32_t samples) const noexcept
		{
			const int conversion_factor = sampling_rate_ / 1000;
			const int payload_in_ms = samples / conversion_factor;
			const size_t bits = (bitrate_ * static_cast<size_t>(payload_in_ms)) / 1000;
			const size_t bytes = bits / 8;
			return bytes;
		}

		void PlcHandler::make_codec_parameters(std::string_view codec) noexcept
		{
			if (codec == "Ulaw")
			{
				bitrate_ = AudioTranscoding::UlawTranscoder::bitrate();
				sampling_rate_ = AudioTranscoding::UlawTranscoder::sampling_rate();
				header_.payload_type = AudioTranscoding::UlawTranscoder::payload_type();
			}
			else if (codec == "Alaw")
			{
				bitrate_ = AudioTranscoding::AlawTranscoder::bitrate();
				sampling_rate_ = AudioTranscoding::AlawTranscoder::sampling_rate();
				header_.payload_type = AudioTranscoding::AlawTranscoder::payload_type();
			}
			else if (codec == "Speex")
			{
				bitrate_ = AudioTranscoding::SpeexTranscoder::bitrate();
				sampling_rate_ = AudioTranscoding::SpeexTranscoder::sampling_rate();
				header_.payload_type = AudioTranscoding::SpeexTranscoder::payload_type();
			}
			else if (codec == "Opus")
			{
				bitrate_ = AudioTranscoding::OpusTranscoder::bitrate();
				sampling_rate_ = AudioTranscoding::OpusTranscoder::sampling_rate();
				header_.payload_type = AudioTranscoding::OpusTranscoder::payload_type();
			}
			else throw std::invalid_argument("Unsupported codec: " + std::string(codec));
		}
	}
}