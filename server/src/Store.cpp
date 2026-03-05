#include "Store.hpp"

#include <fstream>
#include <filesystem>

using namespace std::chrono_literals;

Store::Store(const std::string& config_path)
    : config_path_(config_path)
{
    storage_loader();
    writer_thread_ = std::thread(&Store::writer_loop, this);
    stats_thread_ = std::thread(&Store::stats_loop, this);
}

Store::~Store()
{
    stop_ = true;
    dirty_ = true;
    writer_cv_.notify_all();

    if (writer_thread_.joinable())
        writer_thread_.join();

    if (stats_thread_.joinable())
        stats_thread_.join();
}

request::Response Store::get(const std::string& key)
{
    total_commands_++;
    last_commands_++;

    request::Response resp;
    resp.set_key(key);

    std::lock_guard lg(data_mx_);

    if (auto it = data_.find(key); it != data_.end())
    {
        it->second.reads++;

        resp.set_value(it->second.value);
        resp.set_reads(it->second.reads);
        resp.set_writes(it->second.writes);
    }
    else
    {
        resp.set_error("Key not found");
    }

    return resp;
}

request::Response Store::set(const std::string& key, const std::string& value)
{
    total_commands_++;
    last_commands_++;

    request::Response resp;
    resp.set_key(key);
    resp.set_value(value);

    {
        std::lock_guard lg(data_mx_);
        auto& entry = data_[key];
        entry.value = value;
        entry.writes++;

        resp.set_value(entry.value);
        resp.set_reads(entry.reads);
        resp.set_writes(entry.writes);
    }

    dirty_ = true;
    writer_cv_.notify_one();
    return resp;
}

void Store::storage_loader()
{
    std::ifstream in(config_path_);
    if (!in.is_open())
    {
        return;
    }

    std::string line;
    while (std::getline(in, line))
    {
        if (line.empty())
            continue;

        auto pos = line.find('=');
        if (pos == std::string::npos)
            continue;

        std::string key = line.substr(0, pos);
        std::string value = line.substr(pos + 1);

        if (key.empty())
            continue;

        data_[key].value = value;
    }
}

void Store::writer_loop()
{
    auto create_snapshot = [this]()
    {
        std::unordered_map<std::string, Entry> snapshot;
        {
            std::shared_lock slk(data_mx_);
            snapshot = data_;
        }

        dirty_ = false;
        write_snapshot(snapshot);
    };

    while (!stop_)
    {
        std::unique_lock lk(writer_mx_);
        writer_cv_.wait_for(lk, 1s, [this]
        {
            return dirty_ || stop_;
        });

        if (!dirty_ && !stop_)
            continue;

        lk.unlock();

        try
        {
            create_snapshot();
        }
        catch (const std::exception& e)
        {
            std::cout << "Failed write to file: " << e.what() << std::endl;
        }
    }

    try
    {
        create_snapshot();
    }
    catch (...) {}
}

void Store::write_snapshot(const std::unordered_map<std::string, Entry>& snapshot)
{
    namespace fs = std::filesystem;
    const fs::path target = config_path_;
    const fs::path tmp = target.string() + ".tmp";

    std::ofstream out(tmp, std::ios::trunc);
    if (!out.is_open())
        throw std::runtime_error("Cannot open temp file for write");

    for (const auto& [k, e] : snapshot)
    {
        out << k << '=' << e.value << '\n';
    }

    out.flush();
    out.close();

    std::error_code ec;
    fs::rename(tmp, target, ec);

    if (ec)
    {
        fs::remove(target, ec);
        ec.clear();
        fs::rename(tmp, target, ec);

        if (ec)
            throw std::runtime_error("Rename failed: " + ec.message());
    }
}

void Store::stats_loop()
{
    while (!stop_)
    {
        std::this_thread::sleep_for(5s);

        std::cout
            << "[stats] "
            << "total_cmd_count = " << total_commands_ << " "
            << "last_cmd_count = " << last_commands_
            << std::endl;

        last_commands_ = 0;
    }
}