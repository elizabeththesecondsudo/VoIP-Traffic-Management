#ifndef RTCP_SDES_H
#define RTCP_SDES_H

#include <vector>
#include <span>
#include <optional>
#include <iostream>
#include "RtcpTypeBase.h"

namespace VTM
{
    namespace PacketParser
    {
        class SourceDescription : public RtcpTypeBase
        {
        public:
            struct SdesItem 
            {
                uint8_t type = 0;
                uint8_t length = 0;
                std::vector<uint8_t> data;
            };
            struct SdesBlock 
            {
                uint32_t ssrc = 0;
                std::vector<SdesItem> items;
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

            SourceDescription(std::span<const uint8_t> buffer, uint32_t count);
            ~SourceDescription() noexcept = default;

            const std::vector<SdesBlock>& blocks() const noexcept { return blocks_; }

            friend std::ostream& operator<<(std::ostream& os, const SourceDescription& sdes);

        private:
            void parse_data(std::span<const uint8_t> buffer, uint32_t count);
            void parse_sdes_block(std::span<const uint8_t> buffer, size_t& offset);
            std::optional<SdesItem> parse_sdes_item(std::span<const uint8_t> buffer, size_t& block_len, size_t& offset);
            bool ensure_available(std::span<const uint8_t> buffer, size_t offset, size_t bytes) const;

            std::vector<SdesBlock> blocks_;
        };
    }
} 

#endif // RTCP_SDES_H
