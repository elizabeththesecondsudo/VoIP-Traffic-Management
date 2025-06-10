#ifndef RTCP_RECEPTION_REPORT
#define RTCP_RECEPTION_REPORT
#include "RtcpTypeBase.h"
#include <vector>

namespace VTM
{
	namespace PacketParser
	{
		class ReceptionReport :public RtcpTypeBase
		{
		public:
			static constexpr uint8_t RTCP_RR_ADD_HEADER_SIZE = 4;

			ReceptionReport(std::span<const uint8_t>, uint32_t);
			~ReceptionReport() = default;

			uint32_t ssrc() const { return m_ssrc; }
			const std::vector<BlockReport>& block_reports() const { return m_blockReports; }
			friend std::ostream& operator<<(std::ostream&, const ReceptionReport&);

		private:
			void parse_data(std::span<const uint8_t>, uint32_t);
			void parse_reception_report_ssrc(std::span<const uint8_t>);
			void parse_block_reports(std::span<const uint8_t>, uint32_t);

			uint32_t m_ssrc = 0;                   // SSRC of the receiver
			std::vector<BlockReport> m_blockReports; // Block report data
		};
	}
}

#endif // !RTCP_RECEPTION_REPORT
