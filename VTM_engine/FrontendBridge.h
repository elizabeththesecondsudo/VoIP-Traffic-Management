#ifndef FRONTEND_BRIDGE_H
#define FRONTEND_BRIDGE_H

#include <boost/beast/core.hpp>
#include <boost/beast/websocket.hpp>
#include <boost/asio.hpp>
#include <boost/json.hpp>
#include <queue>
#include <memory>
#include <thread>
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

            void do_accept();
            void on_accept(boost::asio::ip::tcp::socket socket);
            void do_write();
            void do_read();

            static std::expected<boost::json::object, std::string> parse_json_object(const std::string& text);

            boost::asio::io_context io_context_;
            boost::asio::ip::tcp::acceptor acceptor_;
            std::shared_ptr<boost::beast::websocket::stream<boost::beast::tcp_stream>> websocket_stream_;
            std::queue<std::string> outgoing_message_queue_;
            bool is_writing_ = false;
            std::thread io_context_thread_;
            boost::beast::flat_buffer ws_read_buffer_;
        };
    }
}

#endif // FRONTEND_BRIDGE_H
