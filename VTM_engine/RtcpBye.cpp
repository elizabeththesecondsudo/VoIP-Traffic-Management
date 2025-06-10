#include "RtcpBye.h"
#include "Logger.h"

namespace VTM
{
	namespace PacketParser
	{
		Bye::Bye(std::span<const uint8_t> type_info, uint32_t count) :RtcpTypeBase()
		{
			parse_data(type_info, count);
		}

		void Bye::parse_data(std::span<const uint8_t> type_info, uint32_t count)
		{
			if (type_info.size() != static_cast<size_t>((count * sizeof(uint32_t))))
			{
				m_flag = false;
				return;
			}

			size_t offset = 0;
			m_ssrcs.reserve(static_cast<size_t>(count));

			for (int i = 0; i < count; i++)
			{
				uint32_t ssrc = (type_info[offset] << 24) | (type_info[offset + 1] << 16) |
					(type_info[offset + 2] << 8) | type_info[offset + 3];
				m_ssrcs.push_back(ssrc);
			}
		}

		std::ostream& operator<<(std::ostream& os, const Bye& bye)
		{
			if (bye.m_flag)
			{
				os << "RTCP Bye Packet:\n";
				os << "  Number of SSRCs: " << bye.m_ssrcs.size() << "\n";

				if (!bye.m_ssrcs.empty())
				{
					os << "  SSRCs:\n";
					for (const auto& ssrc : bye.m_ssrcs)
					{
						os << "    " << ssrc << "\n";
					}
				}
				else
				{
					os << "  No SSRCs provided.\n";
				}
			}
			else
				os << "Not Bye packet";

			return os;
		}
	}
}