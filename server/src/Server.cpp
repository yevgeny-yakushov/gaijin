#include "Server.hpp"
#include "Session.hpp"

#include <memory>
#include <utility>

Server::Server(asio::io_context& io, asio::thread_pool& workers, uint16_t port)
    : acceptor_(io, tcp::endpoint(tcp::v4(), port))
    , workers_(workers)
    , store_(std::make_shared<Store>("config.txt"))
{}

void Server::start()
{
    accept();
}

void Server::accept()
{
    acceptor_.async_accept([this](boost::system::error_code ec, tcp::socket socket) {
        if (!ec)
        {
            std::make_shared<Session>(std::move(socket), workers_, store_)->start();
        }

        accept();
    });
}