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

	class RtpParsingError final : public BaseError
	{
	public:
		enum class ErrorCode
		{
			TooShort,
			InvalidVersion,
			InvalidPayloadType,
			InvalidCSRCList,
			InvalidExtensionHeader,
			InvalidPadding,
			InvalidPayload
		};

	public:
		RtpParsingError(ErrorCode ec) noexcept : ec_(ec) {}
		~RtpParsingError() noexcept override = default;
		std::string What() const override;

	private:
		ErrorCode ec_;
	};

	class RtcpParsingError final : public BaseError
	{
	public:
		enum class ErrorCode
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
			SrHeaderTooShort,
			SdesHeaderTooShort,
			InvalidSdesItemType,
			MissingSdesItemTypeByte,
			MissingSdesItemLengthByte,
			SdesItemTooLong,
			InvalidSdesBlockPadding,
			RrHeaderTooShort,
			InvalidByePacketSize,
			AppHeaderTooShort,
			MissingAppName,
			AppDataNotAligned
		};

	public:
		RtcpParsingError(ErrorCode ec) noexcept : ec_(ec) {}
		~RtcpParsingError() noexcept override = default;
		std::string What() const override;

	private:
		ErrorCode ec_;
	};

	class FrontendError final : public BaseError
	{
	public:
		enum class ErrorCode
		{
			Accept,
			Handshake,
			Read,
			Write
		};

	public:
		FrontendError(const boost::system::error_code& ec, ErrorCode context) noexcept
			: ec_(ec), context_(context) { }
		~FrontendError() noexcept override = default;
		std::string What() const override;

	private:
		boost::system::error_code ec_;
		ErrorCode context_;
	};
}

#endif // !SYSTEM_ERRORS_H
