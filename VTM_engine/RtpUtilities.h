#ifndef RTP_UTILITIES_H
#define RTP_UTILITIES_H

#include <cstdint>

namespace VTM
{
    namespace PacketHandler
    {
        namespace RtpUtilities
        {
            bool IsTimestampNewer(uint32_t timestamp_a, uint32_t timestamp_b) noexcept;
            bool IsTimestampNewerOrEqual(uint32_t timestamp_a, uint32_t timestamp_b) noexcept;
            bool IsTimestampOlder(uint32_t timestamp_a, uint32_t timestamp_b) noexcept;
            bool IsTimestampOlderOrEqual(uint32_t timestamp_a, uint32_t timestamp_b) noexcept;
            bool IsSequenceNumberNewer(uint16_t seq_num_a, uint16_t seq_num_b) noexcept;
            bool IsWrapAround(uint16_t seq_num_a, uint16_t seq_num_b) noexcept;
        }
    }
}

#endif // RTP_UTILITIES_H
