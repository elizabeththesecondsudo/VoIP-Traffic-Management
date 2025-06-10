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
			static constexpr uint8_t RTCP_APP_ADD_HEADER_SIZE = 8;
			static constexpr size_t RTCP_APP_NAME_SIZE = 4;

			App(std::span<const uint8_t>);
			~App() = default;

			uint32_t ssrc() const { return m_ssrc; }
			std::string app_name() const { return std::string(m_appName.begin(), m_appName.end()); }
			const std::vector<uint8_t>& app_data() const { return m_appData; }
			friend std::ostream& operator<<(std::ostream&, const App&);

		private:
			void parse_data(std::span<const uint8_t>);
			void parse_app_header(std::span<const uint8_t>);
			void parse_application_data(std::span<const uint8_t>);

			uint32_t m_ssrc = 0;                // SSRC of the source
			std::array<uint8_t, RTCP_APP_NAME_SIZE> m_appName = { 0 }; // 4-character application name (e.g., "TEST")
			std::vector<uint8_t> m_appData; // Application-specific data
		};
	}
}


#endif // !RTCP_APP_H
