#ifndef FRONTEND_BRIDGE_H
#define FRONTEND_BRIDGE_H

#include <boost/beast/core.hpp>
#include <boost/beast/websocket.hpp>
#include <boost/asio.hpp>
#include <boost/asio/awaitable.hpp>
#include <boost/json.hpp>
#include <deque>
#include <memory>
#include <string>
#include <expected>
#include <thread>

namespace VTM
{
    namespace FrontendComm
    {
        class FrontendBridge
        {
        public:
            // === Singleton Access ===
            static FrontendBridge& Instance();

        public:
            // === Lifecycle ===
            ~FrontendBridge() noexcept;
            FrontendBridge(const FrontendBridge&) = delete;
            FrontendBridge& operator=(const FrontendBridge&) = delete;

        public:
            // === Public API ===
            void Send(const boost::json::object& msg);

        private:
            // === Internal routines ===
            FrontendBridge();
            boost::asio::awaitable<void> AcceptLoop();
            boost::asio::awaitable<void> WebsocketSession(boost::asio::ip::tcp::socket socket);
            boost::asio::awaitable<void> ReaderLoop();
            boost::asio::awaitable<void> WriterLoop();

        private:
            // === Internal state ===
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
