#ifndef TX_STATISTICS_H
#define TX_STATISTICS_H

#include <cstdint>
#include <cstddef>

namespace VTM
{
	namespace Qos
	{
        class TxStatistics
        {
        public:
            void on_packet_sent(size_t bytes) noexcept;
            uint64_t bytes() const noexcept;
            uint64_t packets() const noexcept;
            void reset() noexcept;

        private:
            uint64_t bytes_sent_ = 0;
            uint64_t packets_sent_ = 0;
        };
	}
}

#endif // !TX_STATISTICS_H
