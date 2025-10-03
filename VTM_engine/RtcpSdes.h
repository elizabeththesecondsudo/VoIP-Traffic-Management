#ifndef RTCP_SDES_H
#define RTCP_SDES_H

#include <vector>
#include <span>
#include <cstdint>
#include <expected>
#include "SystemErrors.h"

namespace VTM
{
    namespace PacketParser
    {
        class RtcpSourceDescription
        {
        public:
            // === Nested Types ===
            struct Block
            {
                struct Item
                {
                    uint8_t type = 0;
                    uint8_t length = 0;
                    std::span<const uint8_t> data;
                };

                uint32_t ssrc = 0;
                std::vector<Item> items;
            };

            enum class SdesType
            {
                End,
                Cname,
                Name,
                Email,
                Phone,
                Loc,
                Tool,
                Note,
                Priv
            };

        public:
            // === Lifecycle ===
            ~RtcpSourceDescription() noexcept = default;

        public:
            // === Accessors ===
            const std::vector<Block>& Blocks() const noexcept { return blocks_; }

        public:
            // === Operators ===
            friend std::ostream& operator<<(std::ostream& os, const RtcpSourceDescription& sdes);

        public:
            // === Friend Parser ===
            friend class RtcpSdesParser;

        private:
            // === Internal State ===
            RtcpSourceDescription() noexcept = default;
            std::vector<Block> blocks_;
        };

        class RtcpSdesParser
        {
        public:
            // === Public API ===
            static std::expected<RtcpSourceDescription, RtcpParsingError> Parse(std::span<const uint8_t> buffer, uint32_t count);

        private:
            // === Internal Helpers ===
            static std::expected<RtcpSourceDescription::Block, RtcpParsingError> MakeBlock(std::span<const uint8_t> buffer, size_t& offset);
            static std::expected<RtcpSourceDescription::Block::Item, RtcpParsingError> MakeItem(std::span<const uint8_t> buffer, size_t& block_len, size_t& offset);
        };
    }
}

#endif // RTCP_SDES_H
