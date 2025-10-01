#include "RtpUtilities.h"
#include "Rtp.h"

namespace VTM
{
	namespace PacketHandler
	{
		namespace RtpUtilities
		{
			bool IsTimestampNewer(uint32_t timestamp_a, uint32_t timestamp_b) noexcept
			{
				return static_cast<int>(timestamp_a - timestamp_b) > 0;
			}

			bool IsTimestampNewerOrEqual(uint32_t timestamp_a, uint32_t timestamp_b) noexcept
			{
				return static_cast<int>(timestamp_a - timestamp_b) >= 0;
			}

			bool IsTimestampOlder(uint32_t timestamp_a, uint32_t timestamp_b) noexcept
			{
				return static_cast<int>(timestamp_a - timestamp_b) < 0;
			}

			bool IsTimestampOlderOrEqual(uint32_t timestamp_a, uint32_t timestamp_b) noexcept
			{
				return static_cast<int>(timestamp_a - timestamp_b) <= 0;
			}

			bool IsSequenceNumberNewer(uint16_t seq_num_a, uint16_t seq_num_b) noexcept
			{
				return seq_num_a == static_cast<uint16_t>(seq_num_b + 1) ||
					(seq_num_a == 0 && seq_num_b == PacketParser::RtpPacket::kMaxSequenceNumber);
			}

			bool IsWrapAround(uint16_t seq_num_a, uint16_t seq_num_b) noexcept
			{
				return seq_num_a == 0 && seq_num_b == PacketParser::RtpPacket::kMaxSequenceNumber;
			}
		}
	}
}