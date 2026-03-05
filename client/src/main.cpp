#include <boost/asio.hpp>

#include "request.pb.h"

#include <iostream>
#include <chrono>
#include <random>
#include <string>
#include <vector>

namespace asio = boost::asio;
using tcp = asio::ip::tcp;

static uint32_t size_to_be(uint32_t v)
{
    return ((v & 0x000000FFu) << 24) |
           ((v & 0x0000FF00u) << 8)  |
           ((v & 0x00FF0000u) >> 8)  |
           ((v & 0xFF000000u) >> 24);
}

static uint32_t size_from_be(uint32_t v) { return size_to_be(v); }

static void send_req(tcp::socket& sock, const request::Request& req)
{
    std::string payload;
    payload.resize(req.ByteSizeLong());
    if (!req.SerializeToArray(payload.data(), static_cast<int>(payload.size())))
        throw std::runtime_error("SerializeToArray failed");

    uint32_t len = static_cast<uint32_t>(payload.size());
    uint32_t len_be = size_to_be(len);

    std::vector<char> out(4 + payload.size());
    std::memcpy(out.data(), &len_be, 4);
    std::memcpy(out.data() + 4, payload.data(), payload.size());

    asio::write(sock, asio::buffer(out));
}

static request::Response recv_resp(tcp::socket& sock)
{
    std::array<char, 4> hdr{};
    asio::read(sock, asio::buffer(hdr));

    uint32_t len_be = 0;
    std::memcpy(&len_be, hdr.data(), 4);
    uint32_t len = size_from_be(len_be);

    std::vector<char> body(len);
    asio::read(sock, asio::buffer(body));

    request::Response msg;
    if (!msg.ParseFromArray(body.data(), static_cast<int>(body.size())))
        throw std::runtime_error("ParseFromArray failed");

    return msg;
}

static tcp::socket connect_with_retry(
    asio::io_context& io,
    const std::string& host,
    const std::string& port)
{
    tcp::resolver resolver(io);
    auto endpoints = resolver.resolve(host, port);

    for (;;)
    {
        tcp::socket sock(io);
        boost::system::error_code ec;
        asio::connect(sock, endpoints, ec);

        if (!ec)
            return sock;

        std::cerr << "Connect failed: " << ec.message() << " (retry...)" << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
}

int main()
{
    try
    {
        std::string host = "127.0.0.1";
        std::string port = "5555";

        std::vector<std::string> keys = {
            "forest","river","cloud","stone","ember","shadow","falcon","harbor","signal","vector",
            "canyon","silver","rocket","breeze","matrix","galaxy","thunder","prism","anchor","cipher",
            "orbit","vertex","fusion","tunnel","beacon","drift","echo","pixel","quantum","lumen",
            "crystal","delta","omega","vertexa","atlas","nova","horizon","flux","zenith","pulse",
            "carbon","neutron","plasma","gravity","spectrum","phase","nexus","binary","kernel","module",
            "buffer","packet","socket","thread","engine","driver","signalx","lambda","tensor","scalar",
            "factor","random","sample","vectora","index","branch","node","cluster","stream","frame",
            "shader","texture","canvas","render","filter","bridge","portal","sector","domain","instance",
            "object","entity","record","schema","ledger","vault","tokenx","ciphera","deltaq","betax",
            "gammaq","alphax","orbitx","helix","spiral","radius","arc","axis","chord","tangent"
        };

        std::mt19937 rng(std::random_device{}());
        std::uniform_int_distribution<int> key_val_dist(0, (int)keys.size() - 1);
        std::uniform_int_distribution<int> pct(1, 100);

        asio::io_context io;
        tcp::socket sock = connect_with_retry(io, host, port);

        for (int i = 0; i < 10000; ++i)
        {
            const std::string& key = keys[key_val_dist(rng)];
            bool do_set = (pct(rng) == 1);

            request::Request req;
            req.set_key(key);

            if (!do_set)
            {
                req.set_cmd(request::GET);
                std::cout << ">>> $get " << key << std::endl;
            }
            else
            {
                req.set_cmd(request::SET);
                req.set_value(keys[key_val_dist(rng)]);
                std::cout << ">>> $set " << key << "=" << req.value() << std::endl;
            }

            try
            {
                send_req(sock, req);
                request::Response resp = recv_resp(sock);

                if (resp.has_error())
                {
                    std::cout << "ERROR: " << resp.error() << std::endl;
                }
                else
                {
                    std::cout
                            << resp.key() << "=" << resp.value()
                            << "\nreads=" << resp.reads()
                            << "\nwrites=" << resp.writes()
                            << std::endl;
                }

                std::cout << std::endl;
            }
            catch (const std::exception& e)
            {
                std::cerr << "Read failed: " << e.what() << " (reconnect)" << std::endl;
                sock = connect_with_retry(io, host, port);
                --i;
                continue;
            }
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << "Fatal: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}