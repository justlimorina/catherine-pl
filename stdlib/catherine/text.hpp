#pragma once

#include <catherine/list.hpp>
#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <string>

namespace catherine::text {

inline int len(const std::string& s) {
    return static_cast<int>(s.size());
}

inline bool isEmpty(const std::string& s) {
    return s.empty();
}

inline bool contains(const std::string& s, const std::string& part) {
    return s.find(part) != std::string::npos;
}

inline int indexOf(const std::string& s, const std::string& part) {
    size_t pos = s.find(part);
    return pos == std::string::npos ? -1 : static_cast<int>(pos);
}

inline int lastIndexOf(const std::string& s, const std::string& part) {
    size_t pos = s.rfind(part);
    return pos == std::string::npos ? -1 : static_cast<int>(pos);
}

inline bool startsWith(const std::string& s, const std::string& pre) {
    if (pre.size() > s.size()) {
        return false;
    }
    return s.compare(0, pre.size(), pre) == 0;
}

inline bool endsWith(const std::string& s, const std::string& suf) {
    if (suf.size() > s.size()) {
        return false;
    }
    return s.compare(s.size() - suf.size(), suf.size(), suf) == 0;
}

inline std::string charAt(const std::string& s, int index) {
    if (index < 0 || index >= static_cast<int>(s.size())) {
        throw std::runtime_error("string index out of bounds: " + std::to_string(index));
    }
    return std::string(1, s[static_cast<size_t>(index)]);
}

inline std::string upper(const std::string& s) {
    std::string out = s;
    for (char& ch : out) {
        ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    }
    return out;
}

inline std::string lower(const std::string& s) {
    std::string out = s;
    for (char& ch : out) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return out;
}

inline std::string trimStart(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) {
        ++start;
    }
    return s.substr(start);
}

inline std::string trimEnd(const std::string& s) {
    size_t end = s.size();
    while (end > 0 && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        --end;
    }
    return s.substr(0, end);
}

inline std::string trim(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) {
        ++start;
    }
    size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        --end;
    }
    return s.substr(start, end - start);
}

inline std::string replace(const std::string& s, const std::string& oldVal, const std::string& newVal) {
    if (oldVal.empty()) {
        return s;
    }
    std::string out = s;
    size_t pos = 0;
    while ((pos = out.find(oldVal, pos)) != std::string::npos) {
        out.replace(pos, oldVal.size(), newVal);
        pos += newVal.size();
    }
    return out;
}

inline std::string sub(const std::string& s, int start, int length) {
    if (length <= 0 || start >= static_cast<int>(s.size())) {
        return "";
    }
    if (start < 0) {
        length += start;
        start = 0;
        if (length <= 0) {
            return "";
        }
    }
    return s.substr(static_cast<size_t>(start), static_cast<size_t>(length));
}

inline std::string reverse(const std::string& s) {
    std::string out = s;
    std::reverse(out.begin(), out.end());
    return out;
}

inline std::string repeat(const std::string& s, int count) {
    if (count <= 0 || s.empty()) {
        return "";
    }
    std::string out;
    out.reserve(s.size() * static_cast<size_t>(count));
    for (int i = 0; i < count; ++i) {
        out += s;
    }
    return out;
}

inline bool isDigit(const std::string& s) {
    if (s.empty()) {
        return false;
    }
    for (char ch : s) {
        if (!std::isdigit(static_cast<unsigned char>(ch))) {
            return false;
        }
    }
    return true;
}

inline bool isAlpha(const std::string& s) {
    if (s.empty()) {
        return false;
    }
    for (char ch : s) {
        if (!std::isalpha(static_cast<unsigned char>(ch))) {
            return false;
        }
    }
    return true;
}

inline catherine::List<std::string> split(const std::string& s, const std::string& sep) {
    catherine::List<std::string> result;
    if (sep.empty()) {
        result.push(s);
        return result;
    }
    size_t start = 0;
    size_t pos = 0;
    while ((pos = s.find(sep, start)) != std::string::npos) {
        result.push(s.substr(start, pos - start));
        start = pos + sep.size();
    }
    result.push(s.substr(start));
    return result;
}

inline std::string join(const catherine::List<std::string>& items, const std::string& sep) {
    const auto& raw = items.raw();
    std::string out;
    for (size_t i = 0; i < raw.size(); ++i) {
        if (i > 0) {
            out += sep;
        }
        out += raw[i];
    }
    return out;
}

} // namespace catherine::text
