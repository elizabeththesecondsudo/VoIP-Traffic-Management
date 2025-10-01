#ifndef UTILS_H
#define UTILS_H

#include <cstdint>
#include <cstddef>
#include <span>

namespace VTM
{
    namespace Utils
    {
        uint16_t ReadUint16(std::span<const uint8_t> buffer, size_t offset);
        uint32_t ReadUint24(std::span<const uint8_t> buffer, size_t offset);
        uint32_t ReadUint32(std::span<const uint8_t> buffer, size_t offset);
        void WriteUint16(std::span<uint8_t> buffer, size_t offset, uint16_t value);
        void WriteUint24(std::span<uint8_t> buffer, size_t offset, uint32_t value);
        void WriteUint32(std::span<uint8_t> buffer, size_t offset, uint32_t value);
        bool EnsureAvailable(std::span<const uint8_t> buffer, size_t offset, size_t bytes) noexcept;
        int RoundDown(int value, int step) noexcept;
    }
}

#endif // UTILS_H
