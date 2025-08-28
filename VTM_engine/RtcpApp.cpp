#include "RtcpApp.h"
#include "Logger.h"
#include <iomanip>
#include "Utils.h"

namespace VTM
{
	namespace PacketParser
	{
		App::App(std::span<const uint8_t> type_info) 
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
			if (type_info.size() < kRtcpAppAddHeaderSize)
			{
				LOG_ERROR("RTCP App packet header too short. Expected at least " + std::to_string(kRtcpAppAddHeaderSize) + " bytes, got " + std::to_string(type_info.size()));
				flag_ = false;
				return;
			}

			ssrc_ = Utils::read_uint32(type_info, 0);
			LOG_DEBUG("Parsed SSRC: " + std::to_string(ssrc_));
		}

		void App::parse_application_data(std::span<const uint8_t> type_info)
		{
			size_t offset = kRtcpAppAddHeaderSize;

			if (offset + app_name_.size() > type_info.size())
			{
				LOG_ERROR("RTCP App packet missing application name bytes.");
				flag_ = false;
				return;
			}

			for (size_t i = 0; i < app_name_.size(); ++i)
			{
				app_name_[i] = type_info[offset + i];
			}

			LOG_DEBUG("Parsed App Name: " + std::string(app_name_.begin(), app_name_.end()));

			offset += app_name_.size();
			size_t data_size = type_info.size() - offset;

			if (data_size % sizeof(uint32_t) != 0)
			{
				LOG_ERROR("RTCP App packet data not aligned to 32-bit words. Data size: " + std::to_string(data_size));
				flag_ = false;
				return;
			}

			app_data_.assign(type_info.begin() + offset, type_info.end());
			LOG_DEBUG("App Data parsed. Total data bytes: " + std::to_string(app_data_.size()));
		}

		std::ostream& operator<<(std::ostream& os, const App& app)
		{
			if (app.flag_)
			{
				os << "Application-Specific Report (App):\n";
				os << "  SSRC: " << app.ssrc_ << "\n";
				os << "  App Name: ";
				for (uint8_t ch : app.app_name_)
				{
					os << static_cast<char>(ch);
				}
				os << "\n";

				os << "  App Data (" << app.app_data_.size() << " bytes):\n  ";
				for (uint8_t byte : app.app_data_)
				{
					os << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(byte) << " ";
				}
				os << std::dec << "\n";
			}
			else os << "Not App packet";

			return os;
		}
	}
}