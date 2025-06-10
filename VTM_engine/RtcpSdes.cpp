#include "RtcpSdes.h"
#include "Logger.h"

namespace VTM
{
	namespace PacketParser
	{
		SourceDescription::SourceDescription(std::span<const uint8_t> type_info, uint32_t count) :RtcpTypeBase()
		{
			parse_data(type_info, count);
		}

		void SourceDescription::parse_data(std::span<const uint8_t> type_info, uint32_t count)
		{
			size_t offset = 0;
			m_blocks.reserve(static_cast<size_t>(count));
			for (int i = 0; i < count; i++)
			{
				parse_sdes_block(type_info, offset);
			}
		}

		void SourceDescription::parse_sdes_block(std::span<const uint8_t> type_info, size_t& offset)
		{
			SdesBlock sdes_block;
			size_t sdes_chunk_len = 0;
			if (type_info.size() - offset < sizeof(uint32_t))
			{
				m_flag = false;
				return;
			}
			sdes_block.ssrc = (type_info[offset] << 24) | (type_info[offset + 1] << 16) | (type_info[offset + 2] << 8) | type_info[offset + 3];
			offset += sizeof(uint32_t);
			sdes_chunk_len += sizeof(uint32_t);

			while (offset < type_info.size())
			{
				auto item = parse_sdes_item(type_info, sdes_chunk_len, offset);
				if (!item)
					return;
				SdesItem sdes_item = *item;
				if (sdes_item.type == RTCP_SDES_END)
					break;
				sdes_block.items.push_back(std::move(sdes_item));
			}
			while ((sdes_chunk_len % sizeof(uint32_t)) != 0 && offset < type_info.size())
			{
				if (type_info[offset++] != 0)
				{
					m_flag = false;
					return;
				}
				sdes_chunk_len++;
			}
			if (sdes_chunk_len % sizeof(uint32_t) != 0)
			{
				m_flag = false;
				return;
			}
			m_blocks.push_back(std::move(sdes_block));
		}

		std::optional<SourceDescription::SdesItem> SourceDescription::parse_sdes_item(std::span<const uint8_t> typeInfo, size_t& sdes_chunk_len, size_t& offset)
		{
			SdesItem item;

			if (typeInfo.size() - offset < sizeof(uint8_t))
			{
				m_flag = false;
				return std::nullopt;
			}
			item.type = typeInfo[offset++];
			sdes_chunk_len++;
			if (item.type == RTCP_SDES_END)
				return std::ref(item);
			if (item.type < RTCP_SDES_CNAME || item.type > RTCP_SDES_PRIV)
			{
				m_flag = false;
				return std::nullopt;
			}

			if (typeInfo.size() - offset < sizeof(uint8_t))
			{
				m_flag = false;
				return std::nullopt;
			}
			item.length = typeInfo[offset++];
			sdes_chunk_len++;

			if (static_cast<size_t>(item.length) > typeInfo.size() - offset)
			{
				m_flag = false;
				return std::nullopt;
			}
			item.data.assign(typeInfo.begin() + offset, typeInfo.begin() + offset + item.length);
			offset += item.data.size();
			sdes_chunk_len += item.data.size();

			return std::ref(item);
		}

		std::ostream& operator<<(std::ostream& os, const SourceDescription& sdes)
		{
			if (sdes.m_flag)
			{
				os << "SDES Blocks:\n";

				for (const auto& block : sdes.m_blocks)
				{
					os << "SSRC: " << block.ssrc << "\n";
					for (const auto& item : block.items)
					{
						os << "  Type: " << static_cast<int>(item.type)
							<< ", Length: " << static_cast<int>(item.length)
							<< ", Data: ";
						for (const auto& byte : item.data)
							os << static_cast<char>(byte);
						os << "\n";
					}
				}
			}
			else
				os << "Not sdes packet";
			return os;
		}
	}
}