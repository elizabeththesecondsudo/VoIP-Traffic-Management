#include <boost/asio/co_spawn.hpp>
#include <boost/asio/use_awaitable.hpp>
#include "FrontendBridge.h"
#include "Logger.h"
#include "RulesConfig.h"
#include "JsonMessageBuilder.h"
#include "SystemErrors.h"

namespace VTM
{
    namespace FrontendComm
    {
        namespace beast = boost::beast;
        namespace websocket = beast::websocket;
        namespace net = boost::asio;
        using tcp = net::ip::tcp;

        FrontendBridge::FrontendBridge()
            : io_context_(),
            acceptor_(net::make_strand(io_context_),
                tcp::endpoint{ tcp::v4(), Config::RulesManager::Instance().Port(AudioRelay::PacketProtocol::WebSocket) })
        {
            net::co_spawn(io_context_, AcceptLoop(), net::detached);
            io_context_thread_ = std::thread([this] { io_context_.run(); });
        }

        FrontendBridge::~FrontendBridge() noexcept
        {
            LOG_INFO("FrontendBridge shutting down");
            beast::error_code ec;
            acceptor_.close(ec);
            io_context_.stop();
            if (io_context_thread_.joinable())
            {
                io_context_thread_.join();
            }
        }

        FrontendBridge& FrontendBridge::Instance()
        {
            static FrontendBridge instance;
            return instance;
        }

        void FrontendBridge::Send(const boost::json::object& msg)
        {
            if (!websocket_stream_ || !websocket_stream_->is_open())
            {
                boost::system::error_code ec = make_error_code(boost::system::errc::not_connected);
                FrontendError error(ec, FrontendError::ErrorCode::Write);
                LOG_ERROR(error.What());
                return;
            }

            std::string serialized = boost::json::serialize(msg);
            outgoing_messages_.push_back(std::move(serialized));

            if (!writing_active_)
            {
                writing_active_ = true;
                net::co_spawn(io_context_, WriterLoop(), net::detached);
            }
        }

        net::awaitable<void> FrontendBridge::AcceptLoop()
        {
            while (true)
            {
                boost::system::error_code ec;
                tcp::socket socket = co_await acceptor_.async_accept(net::redirect_error(net::use_awaitable, ec));

                if (ec)
                {
                    FrontendError error(ec, FrontendError::ErrorCode::Accept);
                    LOG_ERROR(error.What());
                    continue;
                }

                LOG_INFO(std::format("TCP connection accepted from {}", socket.remote_endpoint().address().to_string()));
                net::co_spawn(io_context_, WebsocketSession(std::move(socket)), net::detached);
            }
        }

        net::awaitable<void> FrontendBridge::WebsocketSession(tcp::socket socket)
        {
            websocket_stream_ = std::make_shared<websocket::stream<beast::tcp_stream>>(std::move(socket));

            boost::system::error_code ec;
            co_await websocket_stream_->async_accept(net::redirect_error(net::use_awaitable, ec));

            if (ec)
            {
                FrontendError error(ec, FrontendError::ErrorCode::Handshake);
                LOG_ERROR(error.What());
                co_return;
            }

            LOG_INFO("WebSocket handshake completed successfully");

            net::co_spawn(io_context_, ReaderLoop(), net::detached);
            net::co_spawn(io_context_, WriterLoop(), net::detached);
        }

        net::awaitable<void> FrontendBridge::ReaderLoop()
        {
            while (true)
            {
                boost::system::error_code ec;
                size_t bytes_transferred =
                    co_await websocket_stream_->async_read(ws_read_buffer_, net::redirect_error(net::use_awaitable, ec));

                if (ec)
                {
                    FrontendError error(ec, FrontendError::ErrorCode::Read);
                    LOG_ERROR(error.What());
                    co_return;
                }

                const std::string text = beast::buffers_to_string(ws_read_buffer_.data());
                ws_read_buffer_.consume(bytes_transferred);

                auto parsed = JsonMessageBuilder::ParseJsonObject(text);
                if (!parsed)
                {
                    LOG_ERROR(parsed.error().What());
                    continue;
                }

                auto& obj = *parsed;
                if (!obj.contains("type"))
                {
                    auto ec = make_error_code(boost::system::errc::invalid_argument);
                    FrontendError error(ec, FrontendError::ErrorCode::Read);
                    LOG_ERROR(std::format("{} | raw: {}", error.What(), text));
                    continue;
                }

                const std::string type = std::string(obj.at("type").as_string());
                if (type == "ack")
                {
                    LOG_DEBUG("Received ACK");
                }
                else if (type == "error")
                {
                    const std::string reason = obj.if_contains("reason")
                        ? std::string(obj.at("reason").as_string())
                        : "unknown";
                    LOG_WARNING(std::format("Frontend error: {}", reason));
                }
                else if (type == "config_reload" || type == "session_config_update")
                {
                    LOG_INFO("Received reload request -> reloading rules");
                    Config::RulesManager::Instance().Reload();
                }
                else
                {
                    LOG_WARNING(std::format("[Frontend] Unknown message type '{}' | raw: {}", type, text));
                }
            }
        }

        net::awaitable<void> FrontendBridge::WriterLoop()
        {
            while (!outgoing_messages_.empty())
            {
                std::string msg = std::move(outgoing_messages_.front());
                outgoing_messages_.pop_front();

                boost::system::error_code ec;
                co_await websocket_stream_->async_write(net::buffer(msg), net::redirect_error(net::use_awaitable, ec));

                if (ec)
                {
                    FrontendError error(ec, FrontendError::ErrorCode::Write);
                    LOG_ERROR(error.What());
                    co_return;
                }

                LOG_DEBUG(std::format("Message sent to frontend ({} bytes)", msg.size()));
            }

            writing_active_ = false;
            co_return;
        }
    }
}
