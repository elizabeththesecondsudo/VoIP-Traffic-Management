#ifndef PACKET_LOSS_CONCEALER_H
#define PACKET_LOSS_CONCEALER_H

#include "Rtp.h"
#include <memory>
#include <iostream>

namespace VTM
{
	namespace PacketHandler
	{
		class PlcHandler
		{
		public:
			PlcHandler(uint32_t ssrc, const std::string& codec);
			~PlcHandler() = default;
			std::shared_ptr<std::vector<uint8_t>> get_packet(uint16_t sequence_number, uint32_t timestamp, uint32_t samples);
			void set_ssrc(uint32_t ssrc) noexcept;
			
		private:
			size_t calculate_payload_size(uint32_t samples) const noexcept;
			void make_codec_parameters(const std::string& codec) noexcept;

			PacketParser::RtpPacket::RtpHeader header_;
			int bitrate_ = 0;
			int sample_rate_ = 0;
		};
	}
}

#endif // !PACKET_LOSS_CONCEALER_H
