#pragma once

#include <boost/asio.hpp>
#include <boost/asio/strand.hpp>
#include <boost/asio/thread_pool.hpp>

#include "Store.hpp"
#include "request.pb.h"

#include <deque>

namespace asio = boost::asio;

class Session : public std::enable_shared_from_this<Session> {
private:
    using tcp = asio::ip::tcp;

public:
    Session(
        tcp::socket socket,
        asio::thread_pool& workers,
        const std::shared_ptr<Store>& store);

    void start();

private:
    void read_header();
    void read_body();

    void enqueue_write(request::Response resp);
    void write();

private:
    tcp::socket socket_;
    asio::strand<asio::any_io_executor> strand_;

    std::array<char, 4> header_buf_;
    std::vector<char> body_buf_;

    std::deque<request::Response> outbox_resp_;
    std::vector<char> write_buf_;

    asio::thread_pool& workers_;
    std::shared_ptr<Store> store_;
};