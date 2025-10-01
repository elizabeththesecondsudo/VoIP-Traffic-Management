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
		case RtpParsingErrorCode::TooShort: return "RTP packet is too short to contain a valid header";
		case RtpParsingErrorCode::InvalidVersion: return "RTP version field is invalid (must be 2)";
		case RtpParsingErrorCode::InvalidPayloadType: return "RTP payload type is not supported or reserved for RTCP";
		case RtpParsingErrorCode::InvalidCSRCList: return "RTP packet declares CSRC entries, but not enough data is available";
		case RtpParsingErrorCode::InvalidExtensionHeader: return "RTP packet includes an extension header, but it's malformed or incomplete";
		case RtpParsingErrorCode::InvalidPadding: return "RTP packet indicates padding, but padding size is invalid or corrupt";
		case RtpParsingErrorCode::InvalidPayload: return "RTP payload cannot be extracted or is inconsistent with header";
		default: return "Unknown RTP parsing error";
		}
	}

	std::string RtcpParsingError::What() const
	{
		switch (ec_)
		{
		case RtcpParsingErrorCode::TooSmallForHeader: return "RTCP packet too small to contain a valid common header.";
		case RtcpParsingErrorCode::FirstPacketHasPadding: return "The first RTCP packet in a compound must not have the padding bit set.";
		case RtcpParsingErrorCode::FirstPacketNotSrOrRr: return "The first RTCP packet must be either a Sender Report (SR) or Reception Report (RR).";
		case RtcpParsingErrorCode::InvalidVersion: return "Invalid RTCP version. Expected version 2.";
		case RtcpParsingErrorCode::InvalidPacketType: return "Unrecognized RTCP packet type.";
		case RtcpParsingErrorCode::InvalidPaddingValue: return "RTCP padding value exceeds packet size or is corrupt.";
		case RtcpParsingErrorCode::PacketTooLong: return "RTCP packet length field exceeds actual buffer size.";
		case RtcpParsingErrorCode::TrailingDataAfterLastPacket: return "RTCP compound packet contains trailing bytes after last valid packet.";
		case RtcpParsingErrorCode::InvalidBlockReportSpan: return "Invalid span for block reports. Not enough data for all reports.";
		case RtcpParsingErrorCode::SRHeaderTooShort: return "Sender Report header is too short. Requires at least 24 bytes.";
		case RtcpParsingErrorCode::SdesHeaderTooShort: return "Source Description (SDES) block is too short to contain SSRC.";
		case RtcpParsingErrorCode::InvalidSdesItemType: return "Encountered invalid SDES item type.";
		case RtcpParsingErrorCode::MissingSdesItemTypeByte: return "Missing SDES item type byte in SDES block.";
		case RtcpParsingErrorCode::MissingSdesItemLengthByte: return "Missing SDES item length byte in SDES block.";
		case RtcpParsingErrorCode::SdesItemTooLong: return "SDES item length exceeds available buffer size.";
		case RtcpParsingErrorCode::InvalidSdesBlockPadding: return "SDES block padding is invalid or contains non-zero padding bytes.";
		case RtcpParsingErrorCode::RRHeaderTooShort: return "Reception Report header is too short. Requires at least 4 bytes.";
		case RtcpParsingErrorCode::InvalidByePacketSize: return "RTCP BYE packet size does not match expected size based on count.";
		case RtcpParsingErrorCode::AppHeaderTooShort: return "RTCP APP packet header is too short. Must include SSRC and name.";
		case RtcpParsingErrorCode::MissingAppName: return "RTCP APP packet missing required 4-byte application name.";
		case RtcpParsingErrorCode::AppDataNotAligned: return "RTCP APP data section is not aligned to 32-bit word boundary.";
		default: return "Unknown RTCP parsing error.";
		}
	}

	std::string FrontendError::What() const
	{
		std::string_view context_str;
		switch (context_)
		{
		case FrontendErrorCode::Accept: context_str = "Accept"; break;
		case FrontendErrorCode::Handshake: context_str = "WebSocket handshake"; break;
		case FrontendErrorCode::Read: context_str = "Read"; break;
		case FrontendErrorCode::Write: context_str = "Write"; break;
		default: context_str = "Unknown"; break;
		}

		return std::format("[Frontend] {} failed: {} ({})",
			context_str,
			ec_.message(),
			ec_.value());
	}
}