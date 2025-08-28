#include "Utils.h"
#include <algorithm>
#include <cmath>

namespace VTM
{
	namespace Utils
	{
        uint16_t read_uint16(std::span<const uint8_t> buffer, size_t offset)
        {
            return static_cast<uint16_t>(buffer[offset] << 8 | buffer[offset + 1]);
        }

        uint32_t read_uint24(std::span<const uint8_t> buffer, size_t offset)
        {
            return static_cast<uint32_t>(
                (buffer[offset] << 16) |
                (buffer[offset + 1] << 8) |
                buffer[offset + 2]
                );
        }

        uint32_t read_uint32(std::span<const uint8_t> buffer, size_t offset)
        {
            return static_cast<uint32_t>(
                (buffer[offset] << 24) |
                (buffer[offset + 1] << 16) |
                (buffer[offset + 2] << 8) |
                buffer[offset + 3]
                );
        }

        int round_down(int value, int step) noexcept
        {
            return (value < 0)
                ? ((value - step + 1) / step) * step
                : (value / step) * step;
        }
	}
}