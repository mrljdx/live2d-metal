#pragma once

#include <atomic>
#include <cstdint>

// Counts model frames submitted by the native renderer, independently of UI refreshes.
inline std::atomic<std::int64_t>& LAppRenderedFrames()
{
    static std::atomic<std::int64_t> count{0};
    return count;
}
