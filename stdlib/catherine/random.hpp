#pragma once

#include <cstdint>
#include <random>
#include <stdexcept>

namespace catherine::random {

inline std::mt19937& engine() {
    static std::mt19937 eng(std::random_device{}());
    return eng;
}

inline void seed(int s) {
    engine().seed(static_cast<uint32_t>(s));
}

inline int randInt(int lo, int hi) {
    if (lo > hi) {
        throw std::runtime_error("randInt() requires lo <= hi");
    }
    std::uniform_int_distribution<int> dist(lo, hi);
    return dist(engine());
}

inline double randFloat() {
    std::uniform_real_distribution<double> dist(0.0, 1.0);
    return dist(engine());
}

} // namespace catherine::random
