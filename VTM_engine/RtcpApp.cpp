#include "RtcpApp.h"
#include <iomanip>
#include "Utils.h"

namespace VTM
{
	namespace PacketParser
	{
		std::expected<RtcpApp, RtcpParsingError> RtcpAppParser::Parse(std::span<const uint8_t> type_info)
		{
			RtcpApp app;
			size_t offset = 0;

			if (type_info.size() < RtcpApp::kRtcpAppAddHeaderSize)
			{
				return std::unexpected(RtcpParsingError(RtcpParsingError::ErrorCode::AppHeaderTooShort));
			}
			app.ssrc_ = Utils::ReadUint32(type_info, 0);

			offset += sizeof(uint32_t);
			if (offset + app.app_name_.size() > type_info.size())
			{
				return std::unexpected(RtcpParsingError(RtcpParsingError::ErrorCode::MissingAppName));
			}
			for (size_t i = 0; i < app.app_name_.size(); ++i)
			{
				app.app_name_[i] = type_info[offset + i];
			}

			offset += RtcpApp::kRtcpAppNameSize;
			const size_t data_size = type_info.size() - offset;
			if (data_size % sizeof(uint32_t) != 0)
			{
				return std::unexpected(RtcpParsingError(RtcpParsingError::ErrorCode::AppDataNotAligned));
			}

			app.app_data_ = type_info.subspan(offset, data_size);

			return app;
		}

		std::ostream& operator<<(std::ostream& os, const RtcpApp& app)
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

			return os;
		}
	}
}