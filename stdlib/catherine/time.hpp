#pragma once

#include <chrono>
#include <thread>

namespace catherine::time {

inline std::chrono::steady_clock::time_point& start_time() {
    static auto t0 = std::chrono::steady_clock::now();
    return t0;
}

inline void sleep(int ms) {
    if (ms <= 0) {
        return;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

inline int nowMs() {
    auto now = std::chrono::steady_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now - start_time()).count();
    return static_cast<int>(ms);
}

inline int nowSec() {
    auto now = std::chrono::system_clock::now();
    auto sec = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();
    return static_cast<int>(sec);
}

} // namespace catherine::time
