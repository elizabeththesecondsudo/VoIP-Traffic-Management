#include "FrontendBridge.h"
#include <boost/beast/version.hpp>
#include "Logger.h"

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
			:m_ioContext(), m_writing(false),
			m_acceptor(net::make_strand(m_ioContext), tcp::endpoint{ tcp::v4(), 8080 }) 
		{
			do_accept();
			m_ioContextThread = std::thread([this] { m_ioContext.run(); });
		}

		FrontendBridge::~FrontendBridge()
		{
			LOG_INFO("FrontendBridge shutting down");
			m_ioContext.stop();
			if (m_ioContextThread.joinable())
				m_ioContextThread.join();
		}

		void FrontendBridge::do_accept()
		{
			m_acceptor.async_accept(
				net::make_strand(m_ioContext),
				[this](beast::error_code error, tcp::socket socket)
				{
					if (error)
					{
						LOG_ERROR("Accept error: " + error.message());
					}
					else
					{
						LOG_INFO("TCP connection accepted from: " + socket.remote_endpoint().address().to_string());
						on_accept(std::move(socket));
					}
				});
		}

		void FrontendBridge::on_accept(tcp::socket socket)
		{
			m_ws = std::make_shared<websocket::stream<beast::tcp_stream>>(std::move(socket));
			m_ws->async_accept(
				[this](beast::error_code error)
				{
					if (error)
					{
						LOG_ERROR("WebSocket handshake error: " + error.message());
					}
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
			if (!m_ws || !m_ws->is_open())
			{
				LOG_ERROR("Cannot send: WebSocket not ready or closed");
				return;
			}

			std::string serialized = boost::json::serialize(msg);
			LOG_DEBUG("Enqueuing message to send: " + serialized);
			m_writeQueue.push(std::move(serialized));

			if (!m_writing)
			{
				LOG_DEBUG("Initiating async write...");
				do_write();
			}
		}

		void FrontendBridge::do_write()
		{
			m_writing = true;
			m_ws->async_write(
				net::buffer(m_writeQueue.front()),
				[this](beast::error_code error, size_t bytes_transferred)
				{
					if (error)
					{
						LOG_ERROR("Write error: " + error.message());
						m_writeQueue = std::queue<std::string>{};
						m_writing = false;
						return;
					}

					LOG_DEBUG("Message sent to frontend (" + std::to_string(bytes_transferred) + " bytes)");
					m_writeQueue.pop();

					if (!m_writeQueue.empty())
					{
						do_write();
					}
					else
					{
						m_writing = false;
					}
				});
		}

		void FrontendBridge::do_read()
		{
			m_ws->async_read(
				m_readBuffer,
				[this](beast::error_code error, size_t bytes_transferred)
				{
					if (error)
					{
						LOG_ERROR("Read error: " + error.what());
						return;
					}

					std::string text = boost::beast::buffers_to_string(m_readBuffer.data());
					if (text == "ACK")
					{
						LOG_DEBUG("Positive status from the frontend");
					}
					else if (text == "ERR")
					{
						LOG_WARNING("Negative status from the frontend");
					}
					else
					{
						LOG_WARNING("Unknown message from the frontend");
					}

					m_readBuffer.consume(bytes_transferred);
					do_read();
				});
		}
	}
}