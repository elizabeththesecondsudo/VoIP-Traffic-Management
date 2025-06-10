#ifndef PACKET_LOSS_CONCEALER_H
#define PACKET_LOSS_CONCEALER_H
#include "Rtp.h"
#include <memory>
#include <iostream>

namespace VTM
{
	namespace packetHandler
	{
		class PlcHandler
		{
		public:
			PlcHandler(uint32_t, std::string_view);
			~PlcHandler() = default;
			std::shared_ptr<std::vector<uint8_t>> get_packet(uint16_t, uint32_t, uint32_t);
			void set_ssrc(uint32_t);
			
			friend std::ostream& operator<<(std::ostream& os, const PlcHandler& plc);

		private:
			size_t calculate_payload_size(uint32_t) const;
			void make_codec_parameters(std::string_view);

			PacketParser::RtpPacket::RTPHeader m_header;
			int m_bitrate = 0;
			int m_samplingRate = 0;
		};
	}
}

#endif // !PACKET_LOSS_CONCEALER_H
