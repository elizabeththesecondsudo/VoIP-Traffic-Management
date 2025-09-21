#include "PlcHandler.h"
#include "Codec.h"
#include "Utils.h"

namespace VTM
{
	namespace PacketHandler
	{
		PlcHandler::PlcHandler(uint32_t ssrc, std::string_view codec)
			: header_{
				.version = PacketParser::RtpPacket::kRtpVersion,
				.padding = 0,
				.extension = 0,
				.csrc_count = 0,
				.marker = 0,
				.sequence_number = 0,
				.timestamp = 0,
				.ssrc = ssrc
			}, codec_(AudioTranscoding::codec_info(codec))
		{
			header_.payload_type = static_cast<uint8_t>(codec_.payload_type);
		}

		std::shared_ptr<std::vector<uint8_t>> PlcHandler::get_packet(uint16_t sequence_number, uint32_t timestamp, uint32_t samples)
		{
			const size_t payload_size = calculate_payload_size(samples);

			header_.sequence_number = sequence_number;
			header_.timestamp = timestamp;

			auto packet_ptr = std::make_shared<std::vector<uint8_t>>();
			auto& packet = *packet_ptr;
			packet.resize(PacketParser::RtpPacket::kRtpBasicHeaderSize + payload_size);

			size_t offset = 0;

			// Byte 0: V (2), P (1), X (1), CC (4)
			packet[offset++] = (header_.version << 6) |
				(header_.padding << 5) |
				(header_.extension << 4) |
				(header_.csrc_count & 0x0F);

			// Byte 1: M (1), PT (7)
			packet[offset++] = (header_.marker << 7) |
				(header_.payload_type & 0x7F);

			// Sequence number (16 bits)
			Utils::write_uint16(std::span<uint8_t>(packet).subspan(offset), 0, header_.sequence_number);
			offset += 2;

			// Timestamp (32 bits)
			Utils::write_uint32(std::span<uint8_t>(packet).subspan(offset), 0, header_.timestamp);
			offset += 4;

			// SSRC (32 bits)
			Utils::write_uint32(std::span<uint8_t>(packet).subspan(offset), 0, header_.ssrc);
			offset += 4;

			// Payload: silence (all zeros)
			std::fill(packet.begin() + offset, packet.end(), 0);

			return packet_ptr;
		}

		void PlcHandler::set_ssrc(uint32_t ssrc) noexcept
		{
			header_.ssrc = ssrc;
		}

		size_t PlcHandler::calculate_payload_size(uint32_t samples) const noexcept
		{
			const int conversion_factor = codec_.sample_rate / 1000;
			const int payload_in_ms = samples / conversion_factor;
			const size_t bits = (codec_.bitrate * static_cast<size_t>(payload_in_ms)) / 1000;
			const size_t bytes = bits / 8;
			return bytes;
		}
	}
}