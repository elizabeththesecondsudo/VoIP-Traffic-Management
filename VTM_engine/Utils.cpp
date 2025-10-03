#include "Utils.h"
#include <algorithm>
#include <cmath>

namespace VTM
{
	namespace Utils
	{
        uint16_t ReadUint16(std::span<const uint8_t> buffer, size_t offset)
        {
            return static_cast<uint16_t>(buffer[offset] << 8 | buffer[offset + 1]);
        }

        uint32_t ReadUint24(std::span<const uint8_t> buffer, size_t offset)
        {
            return static_cast<uint32_t>(
                (buffer[offset] << 16) |
                (buffer[offset + 1] << 8) |
                buffer[offset + 2]
                );
        }

        uint32_t ReadUint32(std::span<const uint8_t> buffer, size_t offset)
        {
            return static_cast<uint32_t>(
                (buffer[offset] << 24) |
                (buffer[offset + 1] << 16) |
                (buffer[offset + 2] << 8) |
                buffer[offset + 3]
                );
        }

        void WriteUint16(std::span<uint8_t> buffer, size_t offset, uint16_t value)
        {
            buffer[offset] = static_cast<uint8_t>(value >> 8);
            buffer[offset + 1] = static_cast<uint8_t>(value & 0xFF);
        }

        void WriteUint24(std::span<uint8_t> buffer, size_t offset, uint32_t value)
        {
            buffer[offset] = static_cast<uint8_t>((value >> 16) & 0xFF);
            buffer[offset + 1] = static_cast<uint8_t>((value >> 8) & 0xFF);
            buffer[offset + 2] = static_cast<uint8_t>(value & 0xFF);
        }

        void WriteUint32(std::span<uint8_t> buffer, size_t offset, uint32_t value)
        {
            buffer[offset] = static_cast<uint8_t>((value >> 24) & 0xFF);
            buffer[offset + 1] = static_cast<uint8_t>((value >> 16) & 0xFF);
            buffer[offset + 2] = static_cast<uint8_t>((value >> 8) & 0xFF);
            buffer[offset + 3] = static_cast<uint8_t>(value & 0xFF);
        }

        bool EnsureAvailable(std::span<const uint8_t> buffer, size_t offset, size_t bytes) noexcept
        {
            return bytes <= buffer.size() && offset <= buffer.size() - bytes;
        }

        int RoundDown(int value, int step) noexcept
        {
            return (value < 0)
                ? ((value - step + 1) / step) * step
                : (value / step) * step;
        }
	}
}