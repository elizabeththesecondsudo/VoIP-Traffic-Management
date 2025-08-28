#include "RtcpSdes.h"
#include "Logger.h"
#include "Utils.h"

namespace VTM
{
    namespace PacketParser
    {
        SourceDescription::SourceDescription(std::span<const uint8_t> buffer, uint32_t count) 
        {
            parse_data(buffer, count);
        }

        void SourceDescription::parse_data(std::span<const uint8_t> buffer, uint32_t count) 
        {
            size_t offset = 0;
            LOG_DEBUG("Constructing SourceDescription with " + std::to_string(count) + " block(s).");
            blocks_.reserve(count);

            for (uint32_t i = 0; i < count; ++i) 
            {
                parse_sdes_block(buffer, offset);
                if (!flag_)
                {
                    LOG_ERROR("Failed to parse SDES block #" + std::to_string(i + 1));
                    return;
                }
            }
        }

        void SourceDescription::parse_sdes_block(std::span<const uint8_t> buffer, size_t& offset) 
        {
            if (!ensure_available(buffer, offset, sizeof(uint32_t))) 
            {
                LOG_ERROR("SDES block too short for SSRC.");
                flag_ = false;
                return;
            }

            SdesBlock block;
            block.ssrc = Utils::read_uint32(buffer, offset);
            LOG_DEBUG("SDES block SSRC: " + std::to_string(block.ssrc));
            offset += sizeof(uint32_t);
            size_t block_len = sizeof(uint32_t);

            while (offset < buffer.size()) 
            {
                auto item_opt = parse_sdes_item(buffer, block_len, offset);
                if (!item_opt)
                {
                    LOG_ERROR("Failed to parse SDES item.");
                    return;
                }

                auto& item = *item_opt;
                if (item.type == static_cast<uint8_t>(SdesType::End))
                {
                    LOG_DEBUG("SDES item: END marker found.");
                    break;
                }

                LOG_DEBUG("Parsed SDES item: type=" + std::to_string(item.type) + ", length=" + std::to_string(item.length));
                block.items.push_back(std::move(item));
            }

            // Padding to 32-bit boundary
            while ((block_len % sizeof(uint32_t) != 0) && offset < buffer.size())
            {
                if (buffer[offset++] != 0) 
                {
                    LOG_ERROR("Invalid SDES block padding.");
                    flag_ = false;
                    return;
                }
                ++block_len;
            }

            if (block_len % sizeof(uint32_t) != 0) 
            {
                LOG_ERROR("SDES block not 32-bit aligned after padding.");
                flag_ = false;
                return;
            }

            blocks_.push_back(std::move(block));
        }

        std::optional<SourceDescription::SdesItem> SourceDescription::parse_sdes_item(std::span<const uint8_t> buffer, size_t& block_len, size_t& offset)
        {
            if (!ensure_available(buffer, offset, sizeof(uint8_t))) 
            {
                LOG_ERROR("SDES item type byte missing.");
                flag_ = false;
                return std::nullopt;
            }

            SdesItem item;
            item.type = buffer[offset++];
            ++block_len;

            if (item.type == static_cast<uint8_t>(SdesType::End)) return item;

            if (item.type < static_cast<uint8_t>(SdesType::Cname) || item.type > static_cast<uint8_t>(SdesType::Priv))
            {
                LOG_ERROR("Invalid SDES item type: " + std::to_string(item.type));
                flag_ = false;
                return std::nullopt;
            }

            if (!ensure_available(buffer, offset, sizeof(uint8_t)))
            {
                LOG_ERROR("Missing SDES item length byte.");
                flag_ = false;
                return std::nullopt;
            }

            item.length = buffer[offset++];
            ++block_len;

            if (!ensure_available(buffer, offset, item.length)) 
            {
                LOG_ERROR("Not enough bytes for SDES item data. Length: " + std::to_string(item.length));
                flag_ = false;
                return std::nullopt;
            }

            item.data.assign(buffer.begin() + offset, buffer.begin() + offset + item.length);
            offset += item.length;
            block_len += item.length;

            return item;
        }

        bool SourceDescription::ensure_available(std::span<const uint8_t> buffer, size_t offset, size_t bytes) const 
        {
            return buffer.size() >= offset + bytes;
        }

        std::ostream& operator<<(std::ostream& os, const SourceDescription& sdes) 
        {
            if (!sdes.flag_) 
            {
                os << "Not a valid SDES packet.";
                return os;
            }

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
