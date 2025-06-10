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
			Bye(std::span<const uint8_t>, uint32_t);
			~Bye() = default;
			const std::vector<uint32_t>& ssrcs() const { return m_ssrcs; }
			friend std::ostream& operator<<(std::ostream&, const Bye&);

		private:
			void parse_data(std::span<const uint8_t>, uint32_t);

			std::vector<uint32_t> m_ssrcs; // SSRCs of sources leaving
		};
	}
}

#endif // !RTCP_BYE_H
