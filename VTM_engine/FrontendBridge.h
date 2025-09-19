#ifndef FRONTEND_BRIDGE_H
#define FRONTEND_BRIDGE_H

#include <boost/beast/core.hpp>
#include <boost/beast/websocket.hpp>
#include <boost/asio.hpp>
#include <boost/asio/awaitable.hpp>
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/use_awaitable.hpp>
#include <boost/json.hpp>
#include <deque>
#include <memory>
#include <string>
#include <expected>

namespace VTM
{
    namespace FrontendComm
    {
        class FrontendBridge
        {
        public:
            ~FrontendBridge() noexcept;
            FrontendBridge(const FrontendBridge&) = delete;
            FrontendBridge& operator=(const FrontendBridge&) = delete;
            static FrontendBridge& get_instance();
            void send(const boost::json::object& msg);

        private:
            FrontendBridge();
            boost::asio::awaitable<void> accept_loop();
            boost::asio::awaitable<void> websocket_session(boost::asio::ip::tcp::socket socket);
            boost::asio::awaitable<void> reader_loop();
            boost::asio::awaitable<void> writer_loop();
            static std::expected<boost::json::object, std::string> parse_json_object(const std::string& text);

            boost::asio::io_context io_context_;
            boost::asio::ip::tcp::acceptor acceptor_;
            std::shared_ptr<boost::beast::websocket::stream<boost::beast::tcp_stream>> websocket_stream_;
            std::deque<std::string> outgoing_messages_;
            bool writing_active_ = false;
            std::thread io_context_thread_;
            boost::beast::flat_buffer ws_read_buffer_;
        };
    }
}

#endif // FRONTEND_BRIDGE_H
