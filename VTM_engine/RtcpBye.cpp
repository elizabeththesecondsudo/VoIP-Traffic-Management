#include "RtcpBye.h"
#include "Logger.h"
#include "Utils.h"

namespace VTM
{
	namespace PacketParser
	{
		Bye::Bye(std::span<const uint8_t> type_info, uint32_t count) 
		{
			parse_data(type_info, count);
		}

		void Bye::parse_data(std::span<const uint8_t> type_info, uint32_t count)
		{
			LOG_DEBUG("Constructing RTCP Bye packet with count = " + std::to_string(count));

			const size_t expected_size = static_cast<size_t>(count * sizeof(uint32_t));
			if (type_info.size() != static_cast<size_t>((count * sizeof(uint32_t))))
			{
				LOG_ERROR("RTCP Bye packet has invalid size. Expected: " + std::to_string(expected_size) + ", got: " + std::to_string(type_info.size()));
				flag_ = false;
				return;
			}

			size_t offset = 0;
			ssrcs_.reserve(static_cast<size_t>(count));

			for (uint32_t i = 0; i < count; i++)
			{
				uint32_t ssrc = Utils::read_uint32(type_info, offset);
				LOG_DEBUG("Parsed SSRC #" + std::to_string(i) + ": " + std::to_string(ssrc));
				ssrcs_.push_back(ssrc);
				offset += sizeof(uint32_t);
			}
		}

		std::ostream& operator<<(std::ostream& os, const Bye& bye)
		{
			if (bye.flag_)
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
			}
			else os << "Not Bye packet";

			return os;
		}
	}
}