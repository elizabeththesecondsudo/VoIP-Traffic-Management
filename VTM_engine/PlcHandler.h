#ifndef PACKET_LOSS_CONCEALER_H
#define PACKET_LOSS_CONCEALER_H

#include "Rtp.h"
#include <memory>
#include <stdint.h>
#include "Codec.h"

namespace VTM
{
	namespace PacketHandler
	{
		class PlcHandler
		{
		public:
			using RtpHeader = PacketParser::RtpPacket::RtpHeader;

			PlcHandler(uint32_t ssrc, std::string_view codec);
			~PlcHandler() = default;
			std::shared_ptr<std::vector<uint8_t>> get_packet(uint16_t sequence_number, uint32_t timestamp, uint32_t samples);
			void set_ssrc(uint32_t ssrc) noexcept;
			
		private:
			size_t calculate_payload_size(uint32_t samples) const noexcept;

			RtpHeader header_;
			const AudioTranscoding::CodecInfo& codec_;
		};
	}
}

#endif // !PACKET_LOSS_CONCEALER_H
