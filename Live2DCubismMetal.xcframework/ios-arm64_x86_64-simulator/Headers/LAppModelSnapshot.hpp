#pragma once

#include <mutex>
#include <string>

struct LAppModelSnapshot
{
    std::string directory;
    std::string fileName;
    std::string json;

    static LAppModelSnapshot Read()
    {
        std::lock_guard<std::mutex> lock(Mutex());
        return Current();
    }

    static void Store(LAppModelSnapshot value)
    {
        std::lock_guard<std::mutex> lock(Mutex());
        Current() = std::move(value);
    }

private:
    static LAppModelSnapshot& Current()
    {
        static LAppModelSnapshot snapshot;
        return snapshot;
    }

    static std::mutex& Mutex()
    {
        static std::mutex mutex;
        return mutex;
    }
};
