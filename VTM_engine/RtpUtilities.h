#ifndef RTP_UTILITIES_H
#define RTP_UTILITIES_H

#include <cstdint>

namespace VTM
{
	namespace PacketHandler
	{
		namespace RtpUtilities
		{
			bool is_timestamp_newer(uint32_t timestamp_a, uint32_t timestamp_b) noexcept;
			bool is_timestamp_newer_or_equal(uint32_t timestamp_a, uint32_t timestamp_b) noexcept;
			bool is_timestamp_older(uint32_t timestamp_a, uint32_t timestamp_b) noexcept;
			bool is_timestamp_older_or_equal(uint32_t timestamp_a, uint32_t timestamp_b) noexcept;
			bool is_sequence_number_newer(uint16_t seq_num_a, uint16_t seq_num_b) noexcept;
			bool is_wrap_around(uint16_t seq_num_a, uint16_t seq_num_b) noexcept;
		}
	}
}

#endif // RTP_UTILITIES_H
