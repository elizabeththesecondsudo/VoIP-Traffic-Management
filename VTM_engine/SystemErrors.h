#ifndef SYSTEM_ERRORS_H
#define SYSTEM_ERRORS_H

#include <string>
#include <boost/system/error_code.hpp>
#include <expected>
#include "PacketProtocol.h"

namespace VTM
{
	class BaseError
	{
	public:
		BaseError() noexcept = default;
		virtual ~BaseError() noexcept = default;
		virtual std::string What() const = 0;
	};

	class SocketError final : public BaseError
	{
	public:
		SocketError(const boost::system::error_code& ec, AudioRelay::PacketProtocol protocol) noexcept 
			: ec_(ec), protocol_(protocol) { }
		~SocketError() noexcept override = default;
		std::string What() const override;

	private:
		AudioRelay::PacketProtocol protocol_;
		boost::system::error_code ec_;
	};

	enum class RtpParsingErrorCode
	{
		TooShort,
		InvalidVersion,
		InvalidPayloadType,
		InvalidCSRCList,
		InvalidExtensionHeader,
		InvalidPadding,
		InvalidPayload
	};

	class RtpParsingError final : public BaseError
	{
	public:
		RtpParsingError(RtpParsingErrorCode ec) noexcept : ec_(ec) {}
		~RtpParsingError() noexcept override = default;
		std::string What() const override;

	private:
		RtpParsingErrorCode ec_;
	};

	enum class RtcpParsingErrorCode
	{
		TooSmallForHeader,
		FirstPacketHasPadding,
		FirstPacketNotSrOrRr,
		InvalidVersion,
		InvalidPacketType,
		InvalidPaddingValue,
		PacketTooLong,
		TrailingDataAfterLastPacket,
		InvalidBlockReportSpan,
		SRHeaderTooShort,
		SdesHeaderTooShort,
		InvalidSdesItemType,
		MissingSdesItemTypeByte,
		MissingSdesItemLengthByte,
		SdesItemTooLong,
		InvalidSdesBlockPadding,
		RRHeaderTooShort,
		InvalidByePacketSize,
		AppHeaderTooShort,
		MissingAppName,
		AppDataNotAligned
	};

	class RtcpParsingError final : public BaseError
	{
	public:
		RtcpParsingError(RtcpParsingErrorCode ec) noexcept : ec_(ec) {}
		~RtcpParsingError() noexcept override = default;
		std::string What() const override;

	private:
		RtcpParsingErrorCode ec_;
	};

	enum class FrontendErrorCode
	{
		Accept,
		Handshake,
		Read,
		Write
	};

	class FrontendError final : public BaseError
	{
	public:
		FrontendError(const boost::system::error_code& ec, FrontendErrorCode context) noexcept
			: ec_(ec), context_(context) { }
		~FrontendError() noexcept override = default;
		std::string What() const override;

	private:
		boost::system::error_code ec_;
		FrontendErrorCode context_;
	};
}

#endif // !SYSTEM_ERRORS_H
