#ifndef FRONTED_BRIDGE_H
#define FRONTED_BRIDGE_H

#include <boost/beast/core.hpp>
#include <boost/beast/websocket.hpp>
#include <boost/asio.hpp>
#include <boost/json.hpp>
#include <queue>
#include <memory>
#include <thread>
#include <string>

namespace VTM
{
    namespace FrontendComm
    {
        class FrontendBridge
        {
        public:
            static FrontendBridge& get_instance();
            void send(const boost::json::object&);
            ~FrontendBridge();

        private:
            FrontendBridge();
            FrontendBridge(const FrontendBridge&) = delete;
            FrontendBridge& operator=(const FrontendBridge&) = delete;

            void do_accept();
            void on_accept(boost::asio::ip::tcp::socket socket);
            void do_write();
            void do_read();

            boost::asio::io_context m_ioContext;
            boost::asio::ip::tcp::acceptor m_acceptor;
            std::shared_ptr<boost::beast::websocket::stream<boost::beast::tcp_stream>> m_ws;
            std::queue<std::string> m_writeQueue;
            bool m_writing;
            std::thread m_ioContextThread;
            boost::beast::flat_buffer m_readBuffer;
        };
    }
}

#endif 