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
			static constexpr uint8_t kRtcpRrAddHeaderSize = 4;

			ReceptionReport(std::span<const uint8_t> type_info, uint32_t count);
			~ReceptionReport() noexcept = default;

			uint32_t ssrc() const noexcept { return ssrc_; }
			const std::vector<BlockReport>& block_reports() const noexcept { return block_reports_; }

			friend std::ostream& operator<<(std::ostream& os, const ReceptionReport& report);

		private:
			void parse_data(std::span<const uint8_t> type_info, uint32_t count);
			void parse_reception_report_ssrc(std::span<const uint8_t> type_info);

			uint32_t ssrc_ = 0;                   // SSRC of the receiver
			std::vector<BlockReport> block_reports_; // Block report data
		};
	}
}

#endif // !RTCP_RECEPTION_REPORT
