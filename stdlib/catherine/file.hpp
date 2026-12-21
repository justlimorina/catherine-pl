#pragma once

#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace catherine::file {

inline std::string readFile(const std::string& path) {
    std::ifstream ifs(path);
    if (!ifs.is_open()) {
        throw std::runtime_error("Cannot open file for reading: '" + path + "'");
    }
    std::ostringstream oss;
    oss << ifs.rdbuf();
    return oss.str();
}

inline void writeFile(const std::string& path, const std::string& content) {
    std::ofstream ofs(path, std::ios::out | std::ios::trunc);
    if (!ofs.is_open()) {
        throw std::runtime_error("Cannot open file for writing: '" + path + "'");
    }
    ofs << content;
}

inline void appendFile(const std::string& path, const std::string& content) {
    std::ofstream ofs(path, std::ios::out | std::ios::app);
    if (!ofs.is_open()) {
        throw std::runtime_error("Cannot open file for appending: '" + path + "'");
    }
    ofs << content;
}

inline bool fileExists(const std::string& path) {
    std::error_code ec;
    return std::filesystem::exists(path, ec);
}

inline bool deleteFile(const std::string& path) {
    std::error_code ec;
    return std::filesystem::remove(path, ec);
}

} // namespace catherine::file
