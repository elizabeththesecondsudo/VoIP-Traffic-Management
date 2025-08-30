#ifndef RTCP_BYE_H
#define RTCP_BYE_H

#include <iostream>
#include <span>
#include <vector>
#include "RtcpTypeBase.h"

namespace VTM
{
	namespace PacketParser
	{
		class Bye :public RtcpTypeBase
		{
		public:
			Bye(std::span<const uint8_t> type_info, uint32_t count);
			~Bye() noexcept = default;

			const std::vector<uint32_t>& ssrcs() const noexcept { return ssrcs_; }

			friend std::ostream& operator<<(std::ostream& os, const Bye& bye);

		private:
			void parse_data(std::span<const uint8_t> type_info, uint32_t count);

			std::vector<uint32_t> ssrcs_; // SSRCs of sources leaving
		};
	}
}

#endif // !RTCP_BYE_H
