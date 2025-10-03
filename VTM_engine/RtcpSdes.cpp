#include "RtcpSdes.h"
#include "Utils.h"

namespace VTM
{
    namespace PacketParser
    {
        std::expected<RtcpSourceDescription, RtcpParsingError> RtcpSdesParser::Parse(std::span<const uint8_t> buffer, uint32_t count)
        {
            RtcpSourceDescription sdes;
            size_t offset = 0;

            sdes.blocks_.reserve(static_cast<size_t>(count));
            for (uint32_t i = 0; i < count; ++i)
            {
                auto result = MakeBlock(buffer, offset);
                if (!result)
                {
                    return std::unexpected(result.error());
                }
                sdes.blocks_.push_back(std::move(*result));
            }

            return sdes;
        }

        std::expected<RtcpSourceDescription::Block, RtcpParsingError> RtcpSdesParser::MakeBlock(std::span<const uint8_t> buffer, size_t& offset)
        {
            using SdesBlock = RtcpSourceDescription::Block;
            SdesBlock block;

            if (!Utils::EnsureAvailable(buffer, offset, sizeof(uint32_t)))
            {
                return std::unexpected(RtcpParsingError(RtcpParsingError::ErrorCode::SdesHeaderTooShort));
            }

            block.ssrc = Utils::ReadUint32(buffer, offset);
            offset += sizeof(uint32_t);
            size_t block_len = sizeof(uint32_t);

            while (offset < buffer.size())
            {
                auto result = MakeItem(buffer, block_len, offset);
                if (!result)
                {
                    return std::unexpected(result.error());
                }

                auto& item = *result;
                if (item.type == static_cast<uint8_t>(RtcpSourceDescription::SdesType::End)) break;

                block.items.push_back(std::move(item));
            }

            // Padding to 32-bit boundary
            while ((block_len % sizeof(uint32_t) != 0) && offset < buffer.size())
            {
                if (buffer[offset++] != 0)
                {
                    return std::unexpected(RtcpParsingError(RtcpParsingError::ErrorCode::InvalidSdesBlockPadding));
                }
                ++block_len;
            }

            if (block_len % sizeof(uint32_t) != 0)
            {
                return std::unexpected(RtcpParsingError(RtcpParsingError::ErrorCode::InvalidSdesBlockPadding));
            }

            return block;
        }

        std::expected<RtcpSourceDescription::Block::Item, RtcpParsingError> RtcpSdesParser::MakeItem(std::span<const uint8_t> buffer, size_t& block_len, size_t& offset)
        { 
            using SdesItem = RtcpSourceDescription::Block::Item;
            SdesItem item;

            if (!Utils::EnsureAvailable(buffer, offset, sizeof(uint8_t)))
            {
                return std::unexpected(RtcpParsingError(RtcpParsingError::ErrorCode::MissingSdesItemTypeByte));
            }
            item.type = buffer[offset++];
            ++block_len;

            if (item.type == static_cast<uint8_t>(RtcpSourceDescription::SdesType::End)) return item;
            if (item.type < static_cast<uint8_t>(RtcpSourceDescription::SdesType::Cname) ||
                item.type > static_cast<uint8_t>(RtcpSourceDescription::SdesType::Priv))
            {
                return std::unexpected(RtcpParsingError::ErrorCode::InvalidSdesItemType);
            }

            if (!Utils::EnsureAvailable(buffer, offset, sizeof(uint8_t)))
            {
                return std::unexpected(RtcpParsingError(RtcpParsingError::ErrorCode::MissingSdesItemLengthByte));
            }

            item.length = buffer[offset++];
            ++block_len;

            if (!Utils::EnsureAvailable(buffer, offset, item.length))
            {
                return std::unexpected(RtcpParsingError(RtcpParsingError::ErrorCode::SdesItemTooLong));
            }

            item.data = buffer.subspan(offset, item.length);
            offset += item.length;
            block_len += item.length;

            return item;
        }

        std::ostream& operator<<(std::ostream& os, const RtcpSourceDescription& sdes)
        {
            os << "SDES Blocks:\n";
            for (const auto& block : sdes.blocks_)
            {
                os << "SSRC: " << block.ssrc << "\n";
                for (const auto& item : block.items) {
                    os << "  Type: " << static_cast<int>(item.type)
                        << ", Length: " << static_cast<int>(item.length)
                        << ", Data: ";

                    for (uint8_t byte : item.data)
                        os << static_cast<char>(byte);
                    os << "\n";
                }
            }

            return os;
        }
    }
}