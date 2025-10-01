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
            // === Public API ===
            void OnPacketSent(size_t bytes) noexcept;
            uint64_t Bytes() const noexcept;
            uint64_t Packets() const noexcept;
            void Reset() noexcept;

        private:
            // === Internal State ===
            uint64_t bytes_sent_ = 0;
            uint64_t packets_sent_ = 0;
        };
	}
}

#endif // !TX_STATISTICS_H
