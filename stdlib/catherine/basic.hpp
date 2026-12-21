#pragma once

#include <catherine/runtime.hpp>
#include <catherine/any.hpp>
#include <cctype>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

namespace catherine::basic {

inline void echo(const std::string& s) {
    std::cout << s << '\n';
}

template <typename T>
inline void echo(const T& v) {
    using catherine::to_str;
    std::cout << to_str(v) << '\n';
}

inline void echo_n(const std::string& s) {
    std::cout << s << std::flush;
}

template <typename T>
inline void echo_n(const T& v) {
    using catherine::to_str;
    std::cout << to_str(v) << std::flush;
}

inline void echoErr(const std::string& s) {
    std::cerr << s << '\n';
}

template <typename T>
inline void echoErr(const T& v) {
    using catherine::to_str;
    std::cerr << to_str(v) << '\n';
}

inline std::string read() {
    std::string line;
    std::getline(std::cin, line);
    return line;
}

inline std::string read(const std::string& prompt) {
    std::cout << prompt << std::flush;
    std::string line;
    std::getline(std::cin, line);
    return line;
}

inline int toInt(const std::string& s) {
    size_t idx = 0;
    try {
        int val = std::stoi(s, &idx);
        while (idx < s.size() && std::isspace(static_cast<unsigned char>(s[idx]))) {
            ++idx;
        }
        if (idx != s.size()) {
            throw std::runtime_error("Invalid integer string: '" + s + "'");
        }
        return val;
    } catch (const std::invalid_argument&) {
        throw std::runtime_error("Invalid integer string: '" + s + "'");
    } catch (const std::out_of_range&) {
        throw std::runtime_error("Integer out of range: '" + s + "'");
    }
}

inline int toInt(double x) {
    return static_cast<int>(x);
}

inline double toFloat(const std::string& s) {
    size_t idx = 0;
    try {
        double val = std::stod(s, &idx);
        while (idx < s.size() && std::isspace(static_cast<unsigned char>(s[idx]))) {
            ++idx;
        }
        if (idx != s.size()) {
            throw std::runtime_error("Invalid float string: '" + s + "'");
        }
        return val;
    } catch (const std::invalid_argument&) {
        throw std::runtime_error("Invalid float string: '" + s + "'");
    } catch (const std::out_of_range&) {
        throw std::runtime_error("Float out of range: '" + s + "'");
    }
}

inline double toFloat(int x) {
    return static_cast<double>(x);
}

inline std::string toString(int x) {
    return catherine::to_str(x);
}

inline std::string toString(double x) {
    return catherine::to_str(x);
}

inline std::string toString(bool b) {
    return catherine::to_str(b);
}

inline bool toBool(const std::string& s) {
    if (s == "true" || s == "1") {
        return true;
    }
    if (s == "false" || s == "0") {
        return false;
    }
    throw std::runtime_error("Invalid boolean string: '" + s + "'");
}

inline int readInt() {
    return toInt(read());
}

inline int readInt(const std::string& prompt) {
    return toInt(read(prompt));
}

inline double readFloat() {
    return toFloat(read());
}

inline double readFloat(const std::string& prompt) {
    return toFloat(read(prompt));
}

inline bool readBool() {
    return toBool(read());
}

inline bool readBool(const std::string& prompt) {
    return toBool(read(prompt));
}

inline void input_var(int& v) {
    v = readInt();
}

inline void input_var(double& v) {
    v = readFloat();
}

inline void input_var(bool& v) {
    v = readBool();
}

inline void input_var(std::string& v) {
    v = read();
}

inline void input_var(catherine::Any& v) {
    v = catherine::Any(read());
}

inline void cath_assert(bool cond) {
    if (!cond) {
        throw std::runtime_error("Assertion failed");
    }
}

inline void cath_assert(bool cond, const std::string& msg) {
    if (!cond) {
        throw std::runtime_error("Assertion failed: " + msg);
    }
}

inline int toInt(const catherine::Any& a) {
    return a.asInt();
}

inline double toFloat(const catherine::Any& a) {
    return a.asFloat();
}

inline std::string toString(const catherine::Any& a) {
    return a.toString();
}

inline bool toBool(const catherine::Any& a) {
    return a.asBool();
}

inline std::string type_name(int) { return "int"; }
inline std::string type_name(double) { return "float"; }
inline std::string type_name(bool) { return "bool"; }
inline std::string type_name(const std::string&) { return "string"; }
inline std::string type_name(const char*) { return "string"; }
inline std::string type_name(const catherine::Any& a) { return a.typeName(); }

template <typename T>
inline std::string type_name(const T&) {
    return T::cath_type_name();
}

template <typename T>
inline bool check_type(const T& val, const std::string& expected) {
    return type_name(val) == expected;
}

} // namespace catherine::basic
