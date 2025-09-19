#include "FrontendBridge.h"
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

        void FrontendBridge::send(const boost::json::object& msg)
        {
            if (!websocket_stream_ || !websocket_stream_->is_open())
            {
                LOG_ERROR("Cannot send: WebSocket not ready");
                return;
            }

            std::string serialized = boost::json::serialize(msg);
            outgoing_messages_.push_back(std::move(serialized));

            if (!writing_active_)
            {
                writing_active_ = true;
                net::co_spawn(io_context_, writer_loop(), net::detached);
            }
        }

        FrontendBridge::FrontendBridge()
            : io_context_(),
            acceptor_(net::make_strand(io_context_),
            tcp::endpoint{ tcp::v4(), Config::RulesManager::instance().port(AudioRelay::PacketProtocol::WebSocket) })
        {
            net::co_spawn(io_context_, accept_loop(), net::detached);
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

        net::awaitable<void> FrontendBridge::accept_loop()
        {
            while (true)
            {
                boost::system::error_code error;
                tcp::socket socket = co_await acceptor_.async_accept(net::redirect_error(net::use_awaitable, error));

                if (error)
                {
                    LOG_ERROR(std::format("Accept error: {}", error.message()));
                    continue;
                }

                LOG_INFO(std::format("TCP connection accepted from {}", socket.remote_endpoint().address().to_string()));
                net::co_spawn(io_context_, websocket_session(std::move(socket)), net::detached);
            }
        }

        net::awaitable<void> FrontendBridge::websocket_session(tcp::socket socket)
        {
            websocket_stream_ = std::make_shared<websocket::stream<beast::tcp_stream>>(std::move(socket));

            boost::system::error_code error;
            co_await websocket_stream_->async_accept(net::redirect_error(net::use_awaitable, error));

            if (error)
            {
                LOG_ERROR(std::format("WebSocket handshake error: {}", error.message()));
                co_return;
            }

            LOG_INFO("WebSocket handshake completed successfully");

            net::co_spawn(io_context_, reader_loop(), net::detached);
            net::co_spawn(io_context_, writer_loop(), net::detached);
        }

        net::awaitable<void> FrontendBridge::reader_loop()
        {
            while (true)
            {
                boost::system::error_code error;
                size_t bytes_transferred =
                    co_await websocket_stream_->async_read(ws_read_buffer_, net::redirect_error(net::use_awaitable, error));

                if (error)
                {
                    LOG_ERROR(std::format("Read error: {}", error.message()));
                    co_return;
                }

                const std::string text = beast::buffers_to_string(ws_read_buffer_.data());
                ws_read_buffer_.consume(bytes_transferred);

                auto parsed = parse_json_object(text);
                if (!parsed)
                {
                    LOG_ERROR(std::format("Invalid JSON: {} | raw: {}", parsed.error(), text));
                    continue;
                }

                auto& obj = *parsed;
                if (!obj.contains("type"))
                {
                    LOG_WARNING("Received JSON without type field");
                    continue;
                }

                const std::string type = obj.at("type").as_string().c_str();
                if (type == "ack")
                {
                    LOG_DEBUG("Received ACK");
                }
                else if (type == "error")
                {
                    const std::string reason = obj.if_contains("reason")
                        ? obj.at("reason").as_string().c_str()
                        : "unknown";
                    LOG_WARNING(std::format("Frontend error: {}", reason));
                }
                else if (type == "config_reload" || type == "session_config_update")
                {
                    LOG_INFO("Received reload request -> reloading rules");
                    Config::RulesManager::instance().reload();
                }
                else
                {
                    LOG_WARNING(std::format("Unknown message type: {}", type));
                }
            }
        }

        net::awaitable<void> FrontendBridge::writer_loop()
        {
            while (!outgoing_messages_.empty())
            {
                std::string msg = std::move(outgoing_messages_.front());
                outgoing_messages_.pop_front();

                boost::system::error_code error;
                co_await websocket_stream_->async_write(net::buffer(msg), net::redirect_error(net::use_awaitable, error));

                if (error)
                {
                    LOG_ERROR(std::format("Write error: {}", error.message()));
                    co_return;
                }

                LOG_DEBUG(std::format("Message sent to frontend ({} bytes)", msg.size()));
            }

            writing_active_ = false;
            co_return;
        }

        std::expected<boost::json::object, std::string> FrontendBridge::parse_json_object(const std::string& text)
        {
            boost::system::error_code error;
            auto value = boost::json::parse(text, error);

            if (error) return std::unexpected(std::format("Parse error: {}", error.message()));

            if (!value.is_object()) return std::unexpected("JSON is not an object");

            return value.as_object();
        }
    }
}
