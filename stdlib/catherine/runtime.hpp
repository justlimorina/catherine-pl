#pragma once

#include <sstream>
#include <stdexcept>
#include <string>

namespace catherine {

inline std::string cath_char_at(const std::string& s, int index) {
    if (index < 0 || index >= static_cast<int>(s.size())) {
        throw std::runtime_error("string index out of bounds: " + std::to_string(index));
    }
    return std::string(1, s[static_cast<size_t>(index)]);
}

inline std::string format_float(double v) {
    if (v == 0.0) {
        return "0";
    }
    std::ostringstream oss;
    oss << v;
    return oss.str();
}

inline std::string to_str(int v) {
    return std::to_string(v);
}

inline std::string to_str(double v) {
    return format_float(v);
}

inline std::string to_str(bool v) {
    return v ? "true" : "false";
}

inline std::string to_str(const std::string& v) {
    return v;
}

inline std::string to_str(const char* v) {
    return std::string(v ? v : "");
}

template <typename T>
inline void cath_clear(T& v) {
    v = T{};
}

struct ExitSignal {
    int code;
};

} // namespace catherine
