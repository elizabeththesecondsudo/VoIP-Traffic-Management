#include "RtcpBye.h"
#include "Utils.h"

namespace VTM
{
	namespace PacketParser
	{
		std::expected<RtcpBye, RtcpParsingError> RtcpByeParser::Parse(std::span<const uint8_t> type_info, uint32_t count)
		{
			RtcpBye bye;
			size_t offset = 0;

			if (type_info.size() != static_cast<size_t>((count * sizeof(uint32_t))) ||
				static_cast<size_t>(count) > RtcpBye::kMaxSsrcCount)
			{
				return std::unexpected(RtcpParsingError(RtcpParsingError::ErrorCode::InvalidByePacketSize));
			}

			bye.ssrc_count_ = count;

			for (size_t i = 0; i < count; ++i)
			{
				const uint32_t ssrc = Utils::ReadUint32(type_info, offset);
				bye.ssrcs_[i] = ssrc;
				offset += sizeof(uint32_t);
			}

			return bye;
		}

		std::ostream& operator<<(std::ostream& os, const RtcpBye& bye)
		{
			os << "RTCP Bye Packet:\n";
			os << "  Number of SSRCs: " << bye.ssrcs_.size() << "\n";

			if (!bye.ssrcs_.empty())
			{
				os << "  SSRCs:\n";
				for (const auto& ssrc : bye.ssrcs_)
				{
					os << "\t" << ssrc << "\n";
				}
			}
			else os << "  No SSRCs provided.\n";

			return os;
		}
	}
}