#include "RtcpTypeBase.h"
#include "Logger.h"

namespace VTM
{
	namespace PacketParser
	{
		using BlockReport = RtcpTypeBase::BlockReport;

		std::vector<BlockReport> RtcpTypeBase::make_block_reports(std::span<const uint8_t> blocks_info_view, uint32_t count)
		{
			constexpr size_t kBlockSize = 24;

			std::vector<BlockReport> blocks;
			if (blocks_info_view.size() < static_cast<size_t>(count * kBlockSize))
			{
				LOG_ERROR("Invalid RTCP block reports span. Expected size: " + std::to_string(count * kBlockSize) + ", actual size: " + std::to_string(blocks_info_view.size()));
				flag_ = false;
				return blocks;
			}

			blocks.reserve(static_cast<size_t>(count));
			for (uint32_t i = 0; i < count; ++i)
			{
				size_t offset = static_cast<size_t>(i * kBlockSize);
				auto view = blocks_info_view.subspan(offset, kBlockSize);
				blocks.emplace_back(view);
			}

			return blocks;
		}
	}
}