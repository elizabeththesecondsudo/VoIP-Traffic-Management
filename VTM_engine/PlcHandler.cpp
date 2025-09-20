#include "PlcHandler.h"
#include "Codec.h"

namespace VTM
{
	namespace PacketHandler
	{
		PlcHandler::PlcHandler(uint32_t ssrc, const std::string& codec)
			: header_{
				.version = PacketParser::RtpPacket::kRtpVersion,
				.padding = 0,
				.extension = 0,
				.csrc_count = 0,
				.marker = 0,
				.sequence_number = 0,
				.timestamp = 0,
				.ssrc = ssrc
			}
		{
			make_codec_parameters(codec);
		}

		std::shared_ptr<std::vector<uint8_t>> PlcHandler::get_packet(uint16_t sequence_number, uint32_t timestamp, uint32_t samples)
		{
			const size_t payload_size = calculate_payload_size(samples);

			header_.sequence_number = sequence_number;
			header_.timestamp = timestamp;

			auto packet_ptr = std::make_unique<std::vector<uint8_t>>();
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
			const int conversion_factor = sample_rate_ / 1000;
			const int payload_in_ms = samples / conversion_factor;
			const size_t bits = (bitrate_ * static_cast<size_t>(payload_in_ms)) / 1000;
			const size_t bytes = bits / 8;
			return bytes;
		}

		void PlcHandler::make_codec_parameters(const std::string& codec) noexcept
		{
			const auto& info = AudioTranscoding::codec_info(codec);
			
			header_.payload_type = static_cast<uint8_t>(info.payload_type);
			bitrate_ = info.bitrate;
			sample_rate_ = info.sample_rate;
		}
	}
}