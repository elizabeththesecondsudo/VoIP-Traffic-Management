#include "TxStatistics.h"

namespace VTM
{
    namespace Qos
    {
        void TxStatistics::OnPacketSent(size_t bytes) noexcept
        {
            bytes_sent_ += bytes;
            packets_sent_++;
        }

        uint64_t TxStatistics::Bytes() const noexcept
        {
            return bytes_sent_;
        }

        uint64_t TxStatistics::Packets() const noexcept
        {
            return packets_sent_;
        }

        void TxStatistics::Reset() noexcept
        {
            bytes_sent_ = 0;
            packets_sent_ = 0;
        }
    }
}
