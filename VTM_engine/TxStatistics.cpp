#include "TxStatistics.h"

namespace VTM
{
    namespace Qos
    {
        void TxStatistics::on_packet_sent(size_t bytes) noexcept
        {
            bytes_sent_ += bytes;
            packets_sent_++;
        }

        uint64_t TxStatistics::bytes() const noexcept
        {
            return bytes_sent_;
        }

        uint64_t TxStatistics::packets() const noexcept
        {
            return packets_sent_;
        }

        void TxStatistics::reset() noexcept
        {
            bytes_sent_ = 0;
            packets_sent_ = 0;
        }
    }
}
