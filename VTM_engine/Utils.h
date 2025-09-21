#ifndef UTILS_H
#define UTILS_H

#include <cstdint>
#include <cstddef>
#include <span>

namespace VTM
{
	namespace Utils
	{
		uint16_t read_uint16(std::span<const uint8_t> buffer, size_t offset);
		uint32_t read_uint24(std::span<const uint8_t> buffer, size_t offset);
		uint32_t read_uint32(std::span<const uint8_t> buffer, size_t offset);
		void write_uint16(std::span<uint8_t> buffer, size_t offset, uint16_t value);
		void write_uint24(std::span<uint8_t> buffer, size_t offset, uint32_t value);
		void write_uint32(std::span<uint8_t> buffer, size_t offset, uint32_t value);
		bool ensure_available(std::span<const uint8_t> buffer, size_t offset, size_t bytes) noexcept;
		int round_down(int value, int step) noexcept;
	}
}

#endif // !UTILS_H
