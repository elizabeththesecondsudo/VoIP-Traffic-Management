#ifndef RTP_UTILITIES_H
#define RTP_UTILITIES_H
#include <iostream>

namespace VTM
{
	namespace packetHandler
	{
		class RtpUtilities
		{
		public:
			static bool is_timestamp_newer(uint32_t, uint32_t);
			static bool is_timestamp_newer_or_equal(uint32_t, uint32_t);
			static bool is_timestamp_older(uint32_t, uint32_t);
			static bool is_timestamp_older_or_equal(uint32_t, uint32_t);
			static bool is_sequence_number_newer(uint16_t, uint16_t);
			static bool is_wrap_around(uint16_t, uint16_t);
		};
	}
}

#endif // !RTP_UTILITIES_H
