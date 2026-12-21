#pragma once

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <numeric>
#include <stdexcept>

namespace catherine::math {

constexpr double PI = 3.14159265;
constexpr double E = 2.71828182;

inline int abs(int x) {
    return std::abs(x);
}

inline double abs(double x) {
    return std::fabs(x);
}

inline int min(int a, int b) {
    return std::min(a, b);
}

inline double min(double a, double b) {
    return std::min(a, b);
}

inline int max(int a, int b) {
    return std::max(a, b);
}

inline double max(double a, double b) {
    return std::max(a, b);
}

inline double pow(double base, double exp) {
    return std::pow(base, exp);
}

inline double sqrt(double x) {
    if (x < 0.0) {
        throw std::runtime_error("sqrt() called with negative number");
    }
    return std::sqrt(x);
}

inline double cbrt(double x) {
    return std::cbrt(x);
}

inline int floor(double x) {
    return static_cast<int>(std::floor(x));
}

inline int ceil(double x) {
    return static_cast<int>(std::ceil(x));
}

inline int round(double x) {
    return static_cast<int>(std::round(x));
}

inline double sin(double x) {
    return std::sin(x);
}

inline double cos(double x) {
    return std::cos(x);
}

inline double tan(double x) {
    return std::tan(x);
}

inline double asin(double x) {
    return std::asin(x);
}

inline double acos(double x) {
    return std::acos(x);
}

inline double atan(double x) {
    return std::atan(x);
}

inline double atan2(double y, double x) {
    return std::atan2(y, x);
}

inline double toRad(double deg) {
    return deg * PI / 180.0;
}

inline double toDeg(double rad) {
    return rad * 180.0 / PI;
}

inline double log(double x) {
    if (x <= 0.0) {
        throw std::runtime_error("log() requires a positive number");
    }
    return std::log(x);
}

inline double log10(double x) {
    if (x <= 0.0) {
        throw std::runtime_error("log10() requires a positive number");
    }
    return std::log10(x);
}

inline double log2(double x) {
    if (x <= 0.0) {
        throw std::runtime_error("log2() requires a positive number");
    }
    return std::log2(x);
}

inline double exp(double x) {
    return std::exp(x);
}

inline int clamp(int val, int lo, int hi) {
    if (lo > hi) {
        throw std::runtime_error("clamp() requires lo <= hi");
    }
    return std::clamp(val, lo, hi);
}

inline double clamp(double val, double lo, double hi) {
    if (lo > hi) {
        throw std::runtime_error("clamp() requires lo <= hi");
    }
    return std::clamp(val, lo, hi);
}

inline int sign(int x) {
    return (x > 0) - (x < 0);
}

inline int sign(double x) {
    return (x > 0.0) - (x < 0.0);
}

inline int gcd(int a, int b) {
    return std::gcd(std::abs(a), std::abs(b));
}

inline int lcm(int a, int b) {
    return std::lcm(std::abs(a), std::abs(b));
}

inline double hypot(double a, double b) {
    return std::hypot(a, b);
}

} // namespace catherine::math
