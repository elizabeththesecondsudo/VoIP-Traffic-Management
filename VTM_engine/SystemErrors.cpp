#include "SystemErrors.h"
#include <format>

namespace VTM
{
	std::string SocketError::What() const
	{
		return std::format("{}: {} ({})",
			ProtocolInfoByType(protocol_).name,
			ec_.message(),
			ec_.value());
	}

	std::string RtpParsingError::What() const
	{
		switch (ec_)
		{
		case ErrorCode::TooShort: return "RTP packet is too short to contain a valid header";
		case ErrorCode::InvalidVersion: return "RTP version field is invalid (must be 2)";
		case ErrorCode::InvalidPayloadType: return "RTP payload type is not supported or reserved for RTCP";
		case ErrorCode::InvalidCSRCList: return "RTP packet declares CSRC entries, but not enough data is available";
		case ErrorCode::InvalidExtensionHeader: return "RTP packet includes an extension header, but it's malformed or incomplete";
		case ErrorCode::InvalidPadding: return "RTP packet indicates padding, but padding size is invalid or corrupt";
		case ErrorCode::InvalidPayload: return "RTP payload cannot be extracted or is inconsistent with header";
		default: return "Unknown RTP parsing error";
		}
	}

	std::string RtcpParsingError::What() const
	{
		switch (ec_)
		{
		case ErrorCode::TooSmallForHeader: return "RTCP packet too small to contain a valid common header.";
		case ErrorCode::FirstPacketHasPadding: return "The first RTCP packet in a compound must not have the padding bit set.";
		case ErrorCode::FirstPacketNotSrOrRr: return "The first RTCP packet must be either a Sender Report (SR) or Reception Report (RR).";
		case ErrorCode::InvalidVersion: return "Invalid RTCP version. Expected version 2.";
		case ErrorCode::InvalidPacketType: return "Unrecognized RTCP packet type.";
		case ErrorCode::InvalidPaddingValue: return "RTCP padding value exceeds packet size or is corrupt.";
		case ErrorCode::PacketTooLong: return "RTCP packet length field exceeds actual buffer size.";
		case ErrorCode::TrailingDataAfterLastPacket: return "RTCP compound packet contains trailing bytes after last valid packet.";
		case ErrorCode::InvalidBlockReportSpan: return "Invalid span for block reports. Not enough data for all reports.";
		case ErrorCode::SrHeaderTooShort: return "Sender Report header is too short. Requires at least 24 bytes.";
		case ErrorCode::SdesHeaderTooShort: return "Source Description (SDES) block is too short to contain SSRC.";
		case ErrorCode::InvalidSdesItemType: return "Encountered invalid SDES item type.";
		case ErrorCode::MissingSdesItemTypeByte: return "Missing SDES item type byte in SDES block.";
		case ErrorCode::MissingSdesItemLengthByte: return "Missing SDES item length byte in SDES block.";
		case ErrorCode::SdesItemTooLong: return "SDES item length exceeds available buffer size.";
		case ErrorCode::InvalidSdesBlockPadding: return "SDES block padding is invalid or contains non-zero padding bytes.";
		case ErrorCode::RrHeaderTooShort: return "Reception Report header is too short. Requires at least 4 bytes.";
		case ErrorCode::InvalidByePacketSize: return "RTCP BYE packet size does not match expected size based on count.";
		case ErrorCode::AppHeaderTooShort: return "RTCP APP packet header is too short. Must include SSRC and name.";
		case ErrorCode::MissingAppName: return "RTCP APP packet missing required 4-byte application name.";
		case ErrorCode::AppDataNotAligned: return "RTCP APP data section is not aligned to 32-bit word boundary.";
		default: return "Unknown RTCP parsing error.";
		}
	}

	std::string FrontendError::What() const
	{
		std::string_view context_str;
		switch (context_)
		{
		case ErrorCode::Accept: context_str = "Accept"; break;
		case ErrorCode::Handshake: context_str = "WebSocket handshake"; break;
		case ErrorCode::Read: context_str = "Read"; break;
		case ErrorCode::Write: context_str = "Write"; break;
		default: context_str = "Unknown"; break;
		}

		return std::format("[Frontend] {} failed: {} ({})",
			context_str,
			ec_.message(),
			ec_.value());
	}
}