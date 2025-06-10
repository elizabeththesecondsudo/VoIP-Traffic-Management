#include "RtpUtilities.h"
#include "Rtp.h"

namespace VTM
{
	namespace packetHandler
	{
		bool RtpUtilities::is_timestamp_newer(uint32_t timestamp_a, uint32_t timestamp_b)
		{
			return static_cast<int>(timestamp_a - timestamp_b) > 0;
		}

		bool RtpUtilities::is_timestamp_newer_or_equal(uint32_t timestamp_a, uint32_t timestamp_b)
		{
			return static_cast<int>(timestamp_a - timestamp_b) >= 0;
		}

		bool RtpUtilities::is_timestamp_older(uint32_t timestamp_a, uint32_t timestamp_b)
		{
			return static_cast<int>(timestamp_a - timestamp_b) < 0;
		}

		bool RtpUtilities::is_timestamp_older_or_equal(uint32_t timestamp_a, uint32_t timestamp_b)
		{
			return static_cast<int>(timestamp_a - timestamp_b) <= 0;
		}

		bool RtpUtilities::is_sequence_number_newer(uint16_t seq_num_a, uint16_t seq_num_b)
		{
			return seq_num_a == seq_num_b + 1 ||
				(seq_num_a == 0 && seq_num_b == PacketParser::RtpPacket::MAX_SEQUENCE_NUMBER);
		}

		bool RtpUtilities::is_wrap_around(uint16_t seq_num_a, uint16_t seq_num_b)
		{
			return seq_num_a == 0 && seq_num_b == PacketParser::RtpPacket::MAX_SEQUENCE_NUMBER;
		}
	}
}