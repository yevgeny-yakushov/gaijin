#pragma once

#include "request.pb.h"

#include <string>
#include <thread>
#include <unordered_map>
#include <condition_variable>
#include <shared_mutex>
#include <mutex>
#include <atomic>
#include <chrono>

class Store {
public:
    Store(const std::string& config_path);
    ~Store();

    request::Response get(const std::string& key);
    request::Response set(const std::string& key, const std::string& value);

private:
    struct Entry
    {
        std::string value;
        uint32_t reads = 0;
        uint32_t writes = 0;
    };

    void storage_loader();
    void writer_loop();
    void write_snapshot(const std::unordered_map<std::string, Entry>& snapshot);
    void stats_loop();

private:
    const std::string config_path_;

    mutable std::shared_mutex data_mx_;
    std::unordered_map<std::string, Entry> data_;

    std::atomic<bool> dirty_{false};
    std::mutex writer_mx_;
    std::condition_variable writer_cv_;

    std::thread writer_thread_;
    std::thread stats_thread_;

    std::atomic<bool> stop_{false};

    std::atomic<uint64_t> total_commands_{0};
    std::atomic<uint64_t> last_commands_{0};
};