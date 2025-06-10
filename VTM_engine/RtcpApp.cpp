#include "RtcpApp.h"
#include "Logger.h"
#include <iomanip>

namespace VTM
{
	namespace PacketParser
	{
		App::App(std::span<const uint8_t> type_info) :RtcpTypeBase()
		{
			parse_data(type_info);
		}

		void App::parse_data(std::span<const uint8_t> type_info)
		{
			parse_app_header(type_info);
			parse_application_data(type_info);
		}

		void App::parse_app_header(std::span<const uint8_t> type_info)
		{
			size_t offset = 0;
			if (type_info.size() < RTCP_APP_ADD_HEADER_SIZE)
			{
				m_flag = false;
				return;
			}
			m_ssrc = (type_info[offset] << 24) | (type_info[offset + 1] << 16) | (type_info[offset + 2] << 8) | type_info[offset + 3];
		}

		void App::parse_application_data(std::span<const uint8_t> type_info)
		{
			size_t offset = RTCP_APP_ADD_HEADER_SIZE;

			for (size_t i = 0; i < m_appName.size(); ++i)
				m_appName[i] = type_info[offset + i];

			offset += m_appName.size();
			size_t data_size = type_info.size() - offset;
			if (data_size % sizeof(uint32_t) != 0)
			{
				m_flag = false;
				return;
			}
			m_appData.assign(type_info.begin() + offset, type_info.end());
		}

		std::ostream& operator<<(std::ostream& os, const App& app)
		{
			if (app.m_flag)
			{
				os << "Application-Specific Report (App):\n";
				os << "  SSRC: " << app.m_ssrc << "\n";
				os << "  App Name: ";
				for (const auto ch : app.m_appName)
				{
					os << static_cast<char>(ch);
				}
				os << "\n";

				os << "  App Data (" << app.m_appData.size() << " bytes):\n  ";
				for (const auto& byte : app.m_appData)
				{
					os << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(byte) << " ";
				}
				os << std::dec << "\n";
			}
			else
				os << "Not App packet";

			return os;
		}
	}
}