#include "server.hpp"

#include <boost/asio.hpp>
#include <boost/asio/thread_pool.hpp>

#include <iostream>
#include <thread>
#include <vector>

namespace asio = boost::asio;

int main()
{
    try
    {
        const uint16_t port = 5555;
        const unsigned io_threads = std::max(1u, std::thread::hardware_concurrency());
        const unsigned worker_threads = std::max(2u, io_threads);

        asio::io_context io;
        asio::thread_pool workers(worker_threads);

        Server server(io, workers, port);
        server.start();

        std::vector<std::thread> threads;
        threads.reserve(io_threads);

        for (unsigned i = 0; i < io_threads; ++i)
        {
            threads.emplace_back([&] { io.run(); });
        }

        for (auto& t : threads)
            t.join();

        workers.join();
    }
    catch (const std::exception& e)
    {
        std::cerr << "Fatal: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}