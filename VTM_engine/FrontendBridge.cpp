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
            : io_context_(),
            acceptor_(net::make_strand(io_context_),
                tcp::endpoint{ tcp::v4(), RulesManager::get_instance().get_port(VTM::AudioRelay::PacketProtocol::WebSocket) })
        {
            do_accept();
            io_context_thread_ = std::thread([=] { io_context_.run(); });
        }

        FrontendBridge::~FrontendBridge() noexcept
        {
            LOG_INFO("FrontendBridge shutting down");
            beast::error_code ec;
            acceptor_.close(ec);
            io_context_.stop();
            if (io_context_thread_.joinable()) io_context_thread_.join();
        }

        void FrontendBridge::do_accept()
        {
            acceptor_.async_accept(
                net::make_strand(io_context_),
                [=](beast::error_code error, tcp::socket socket)
                {
                    if (error)  LOG_ERROR("Accept error: " + error.message());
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
                LOG_ERROR("Cannot read: WebSocket not ready or closed");
                return;
            }

            websocket_stream_->async_read(
                ws_read_buffer_,
                [=](beast::error_code error, size_t bytes_transferred)
                {
                    if (error)
                    {
                        LOG_ERROR("Read error: " + error.message());
                        return;
                    }

                    const std::string text = boost::beast::buffers_to_string(ws_read_buffer_.data());
                    ws_read_buffer_.consume(bytes_transferred);

                    auto parsed_result = parse_json_object(text);
                    if (!parsed_result)
                    {
                        LOG_ERROR(parsed_result.error());
                        LOG_ERROR("Message content: " + text);
                        do_read();
                        return;
                    }

                    auto& parsed = *parsed_result;
                    if (!parsed.contains("type"))
                    {
                        LOG_WARNING("Received JSON message without type field: " + text);
                        do_read();
                        return;
                    }

                    std::string type = parsed.at("type").as_string().c_str();

                    if (type == "ack")
                    {
                        LOG_DEBUG("Received ACK from frontend");
                    }
                    else if (type == "error")
                    {
                        std::string reason = parsed.if_contains("reason") ?
                            parsed.at("reason").as_string().c_str() : "unknown";
                        LOG_WARNING("Received error from frontend: " + reason);
                    }
                    else if (type == "config_reload")
                    {
                        LOG_INFO("Received config_reload -> Reloading rules");
                        RulesManager::get_instance().reload();
                    }
                    else if (type == "session_config_update")
                    {
                        LOG_INFO("Received session_config_update -> Reloading session rules");
                        RulesManager::get_instance().reload();
                    }
                    else
                    {
                        LOG_WARNING("Unknown JSON message type received: " + type);
                    }

                    do_read();
                });
        }

        std::expected<boost::json::object, std::string> FrontendBridge::parse_json_object(const std::string& text)
        {
            boost::system::error_code error;
            auto value = boost::json::parse(text, error);

            if (error) return std::unexpected("Parse error: " + error.message());

            if (!value.is_object()) return std::unexpected("JSON is not an object");

            return value.as_object();
        }
    }
}
