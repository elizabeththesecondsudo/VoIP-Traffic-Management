#include "RtcpTypeBase.h"

namespace VTM
{
	namespace PacketParser
	{
		void RtcpTypeBase::make_block_report(BlockReport& block, std::span<const uint8_t> block_report)
		{
			size_t offset = 0;
			block.ssrc = (block_report[offset] << 24) | (block_report[offset + 1] << 16) | (block_report[offset + 2] << 8) | block_report[offset + 3];
			offset += 4;
			block.fraction_lost = block_report[offset++];
			block.total_lost = (block_report[offset + 1] << 16) | (block_report[offset + 2] << 8) | block_report[offset + 3];
			offset += 3;
			block.last_seq = (block_report[offset] << 24) | (block_report[offset + 1] << 16) | (block_report[offset + 2] << 8) | block_report[offset + 3];
			offset += 4;
			block.jitter = (block_report[offset] << 24) | (block_report[offset + 1] << 16) | (block_report[offset + 2] << 8) | block_report[offset + 3];
			offset += 4;
			block.last_SR_time = (block_report[offset] << 24) | (block_report[offset + 1] << 16) | (block_report[offset + 2] << 8) | block_report[offset + 3];
			offset += 4;
			block.delay_since_SR = (block_report[offset] << 24) | (block_report[offset + 1] << 16) | (block_report[offset + 2] << 8) | block_report[offset + 3];
		}
	}
}
