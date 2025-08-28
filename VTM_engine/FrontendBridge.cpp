#include "FrontendBridge.h"
#include <boost/beast/version.hpp>
#include "Logger.h"
#include "PacketProtocol.h"
#include "RulesConfig.h"

namespace VTM
{
	namespace FrontendComm
	{
		namespace beast = boost::beast;
		namespace websocket = beast::websocket;
		namespace net = boost::asio;
		using tcp = net::ip::tcp;

		FrontendBridge& FrontendBridge::get_instance()
		{
			static FrontendBridge instance;
			return instance;
		}

		FrontendBridge::FrontendBridge()
			:io_context_(), acceptor_(net::make_strand(io_context_), 
			tcp::endpoint{ tcp::v4(), RulesManager::get_instance().get_port(AudioRelay::PacketProtocol::WebSocket)})
		{
			do_accept();
			io_context_thread_ = std::thread([=] { io_context_.run(); });
		}

		FrontendBridge::~FrontendBridge() noexcept
		{
			LOG_INFO("FrontendBridge shutting down");
			io_context_.stop();
			if (io_context_thread_.joinable()) io_context_thread_.join();
		}

		void FrontendBridge::do_accept()
		{
			acceptor_.async_accept(
				net::make_strand(io_context_),
				[=](beast::error_code error, tcp::socket socket)
				{
					if (error) LOG_ERROR("Accept error: " + error.message());
					else
					{
						LOG_INFO("TCP connection accepted from: " + socket.remote_endpoint().address().to_string());
						on_accept(std::move(socket));
					}
				});
		}

		void FrontendBridge::on_accept(tcp::socket socket)
		{
			websocket_stream_ = std::make_shared<websocket::stream<beast::tcp_stream>>(std::move(socket));
			websocket_stream_->async_accept(
				[=](beast::error_code error)
				{
					if (error) LOG_ERROR("WebSocket handshake error: " + error.message());
					else
					{
						LOG_INFO("WebSocket handshake completed successfully");
						do_read();
					}
				});

			do_accept();
		}

		void FrontendBridge::send(const boost::json::object& msg)
		{
			if (!websocket_stream_ || !websocket_stream_->is_open())
			{
				LOG_ERROR("Cannot send: WebSocket not ready or closed");
				return;
			}

			std::string serialized = boost::json::serialize(msg);
			LOG_DEBUG("Enqueuing message to send: " + serialized);
			outgoing_message_queue_.push(std::move(serialized));

			if (!is_writing_)
			{
				LOG_DEBUG("Initiating async write...");
				do_write();
			}
		}

		void FrontendBridge::do_write()
		{
			is_writing_ = true;
			websocket_stream_->async_write(
				net::buffer(outgoing_message_queue_.front()),
				[=](beast::error_code error, size_t bytes_transferred)
				{
					if (error)
					{
						LOG_ERROR("Write error: " + error.message());
						outgoing_message_queue_ = std::queue<std::string>{};
						is_writing_ = false;
						return;
					}

					LOG_DEBUG("Message sent to frontend (" + std::to_string(bytes_transferred) + " bytes)");
					outgoing_message_queue_.pop();

					if (!outgoing_message_queue_.empty()) do_write();
					else is_writing_ = false;
				});
		}

		void FrontendBridge::do_read()
		{
			if (!websocket_stream_ || !websocket_stream_->is_open())
			{
				LOG_ERROR("Cannot send: WebSocket not ready or closed");
				return;
			}

			websocket_stream_->async_read(
				ws_read_buffer_,
				[=](beast::error_code error, size_t bytes_transferred)
				{
					if (error)
					{
						LOG_ERROR("Read error: " + error.what());
						return;
					}

					const std::string text = boost::beast::buffers_to_string(ws_read_buffer_.data());
					if (text == "ACK") LOG_DEBUG("Positive status from the frontend");
					else if (text == "ERR") LOG_WARNING("Negative status from the frontend");
					else LOG_WARNING("Unknown message from the frontend");

					ws_read_buffer_.consume(bytes_transferred);
					do_read();
				});
		}
	}
}