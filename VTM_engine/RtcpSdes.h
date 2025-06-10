#ifndef RTCP_SDES_H
#define RTCP_SDES_H
#include <iostream>
#include <span>
#include <vector>
#include <optional>
#include <functional>
#include "RtcpTypeBase.h"

namespace VTM
{
	namespace PacketParser
	{
		class SourceDescription :public RtcpTypeBase
		{
		public:
			struct SdesItem
			{
				uint8_t type;             // Type of SDES item (e.g., CNAME, NAME)
				uint8_t length;           // Length of the SDES item data
				std::vector<uint8_t> data; // SDES item data (e.g., CNAME value)
			};
			struct SdesBlock
			{
				uint32_t ssrc;            // SSRC of the source
				std::vector<SdesItem> items; // List of SDES items
			};

			enum SDESType : uint8_t
			{
				RTCP_SDES_END = 0,
				RTCP_SDES_CNAME = 1,
				RTCP_SDES_NAME = 2,
				RTCP_SDES_EMAIL = 3,
				RTCP_SDES_PHONE = 4,
				RTCP_SDES_LOC = 5,
				RTCP_SDES_TOOL = 6,
				RTCP_SDES_NOTE = 7,
				RTCP_SDES_PRIV = 8
			};

			SourceDescription(std::span<const uint8_t>, uint32_t);
			~SourceDescription() = default;
			const std::vector<SdesBlock>& blocks() const { return m_blocks; }
			friend std::ostream& operator<<(std::ostream&, const SourceDescription&);

		private:
			void parse_data(std::span<const uint8_t>, uint32_t);
			void parse_sdes_block(std::span<const uint8_t>, size_t&);
			std::optional<SdesItem> parse_sdes_item(std::span<const uint8_t>, size_t&, size_t&);

			std::vector<SdesBlock> m_blocks; // List of SDES blocks
		};
	}
}


#endif // !RTCP_SDES_H
