#pragma once

#include <boost/asio.hpp>

#include "Store.hpp"

namespace asio = boost::asio;

class Server {
private:
    using tcp = asio::ip::tcp;

public:
    Server(
        asio::io_context& io,
        asio::thread_pool& workers,
        uint16_t port);

    void start();

private:
    void accept();

private:
    tcp::acceptor acceptor_;
    asio::thread_pool& workers_;
    std::shared_ptr<Store> store_;
};