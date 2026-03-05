#include "Session.hpp"

#include <boost/asio/post.hpp>
#include <boost/asio/read_until.hpp>
#include <boost/asio/write.hpp>

#include <iostream>
#include <vector>

static uint32_t size_to_be(uint32_t v)
{
    return ((v & 0x000000FFu) << 24) |
           ((v & 0x0000FF00u) << 8)  |
           ((v & 0x00FF0000u) >> 8)  |
           ((v & 0xFF000000u) >> 24);
}

static uint32_t size_from_be(uint32_t v) { return size_to_be(v); }

Session::Session(
    tcp::socket socket,
    asio::thread_pool& workers,
    const std::shared_ptr<Store>& store)
    : socket_(std::move(socket))
    , strand_(asio::make_strand(socket_.get_executor()))
    , workers_(workers)
    , store_(store)
{}

void Session::start()
{
    read_header();
}

void Session::read_header()
{
    auto self = shared_from_this();

    asio::async_read(socket_, asio::buffer(header_buf_),
        asio::bind_executor(strand_,
            [this, self](boost::system::error_code ec, std::size_t)
            {
                if (ec) return;

                uint32_t len_be = 0;
                std::memcpy(&len_be, header_buf_.data(), 4);
                const uint32_t len = size_from_be(len_be);

                body_buf_.assign(len, 0);
                read_body();
            }));
}

void Session::read_body()
{
    auto self = shared_from_this();

    asio::async_read(socket_, boost::asio::buffer(body_buf_),
        asio::bind_executor(strand_,
            [this, self](boost::system::error_code ec, std::size_t)
            {
                if (ec) return;

                request::Request req;
                if (!req.ParseFromArray(body_buf_.data(), static_cast<int>(body_buf_.size())))
                {
                    std::cout << "ParseFromArray failed" << std::endl;
                    return;
                }

                asio::post(workers_, [this, self, req = std::move(req)]() mutable {

                    request::Response resp;

                    if (req.cmd() == request::GET)
                    {
                        resp = store_->get(req.key());
                    }
                    else if (req.cmd() == request::SET)
                    {
                        resp = store_->set(req.key(), req.value());
                    }
                    else
                    {
                        resp.set_error("Unknown command");
                    }

                    asio::post(strand_, [this, self, resp = std::move(resp)]() mutable {
                        enqueue_write(std::move(resp));
                    });
                });

                read_header();
            }));
}

void Session::enqueue_write(request::Response resp)
{
    const bool write_in_progress = !outbox_resp_.empty();
    outbox_resp_.push_back(std::move(resp));

    if (!write_in_progress)
        write();
}

void Session::write()
{
    auto resp = outbox_resp_.front();

    std::string payload;
    payload.resize(resp.ByteSizeLong());
    resp.SerializeToArray(payload.data(), static_cast<int>(payload.size()));

    uint32_t len = static_cast<uint32_t>(payload.size());
    uint32_t len_be = size_to_be(len);

    write_buf_.resize(4 + payload.size());
    std::memcpy(write_buf_.data(), &len_be, 4);
    std::memcpy(write_buf_.data() + 4, payload.data(), payload.size());

    auto self = shared_from_this();

    asio::async_write(socket_, asio::buffer(write_buf_),
        asio::bind_executor(strand_,
            [this, self](boost::system::error_code ec, std::size_t)
            {
                if (ec)
                {
                    std::cout << "Failed post resp: " << ec.message() << std::endl;
                    return;
                }

                outbox_resp_.pop_front();

                if (!outbox_resp_.empty())
                    write();
            }
        )
    );
}