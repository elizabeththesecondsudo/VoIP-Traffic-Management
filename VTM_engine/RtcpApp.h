#ifndef RTCP_APP_H
#define RTCP_APP_H

#include <iostream>
#include <span>
#include <vector>
#include <array>
#include <string>
#include "RtcpTypeBase.h"

namespace VTM
{
	namespace PacketParser
	{
		class App  :public RtcpTypeBase
		{
		public:
			static constexpr uint8_t kRtcpAppAddHeaderSize = 8;
			static constexpr size_t kRtcpAppNamesize = 4;

			App(std::span<const uint8_t> type_info);
			~App() noexcept = default;

			uint32_t ssrc() const noexcept { return ssrc_; }
			std::string app_name() const { return std::string(app_name_.begin(), app_name_.end()); }
			const std::vector<uint8_t>& app_data() const noexcept { return app_data_; }

			friend std::ostream& operator<<(std::ostream& os, const App& app);

		private:
			void parse_data(std::span<const uint8_t> type_info);
			void parse_app_header(std::span<const uint8_t> type_info);
			void parse_application_data(std::span<const uint8_t> type_info);

			uint32_t ssrc_ = 0;                // SSRC of the source
			std::array<uint8_t, kRtcpAppNamesize> app_name_ = { 0 }; // 4-character application name (e.g., "TEST")
			std::vector<uint8_t> app_data_; // Application-specific data
		};
	}
}


#endif // !RTCP_APP_H
