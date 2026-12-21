#pragma once

#include <catherine/runtime.hpp>
#include <cctype>
#include <stdexcept>
#include <string>
#include <variant>

namespace catherine {

class Any {
public:
    using Storage = std::variant<std::monostate, int, double, bool, std::string>;

    Any() : data_(std::monostate{}) {}
    Any(int v) : data_(v) {}
    Any(double v) : data_(v) {}
    Any(bool v) : data_(v) {}
    Any(const std::string& v) : data_(v) {}
    Any(std::string&& v) : data_(std::move(v)) {}
    Any(const char* v) : data_(std::string(v ? v : "")) {}

    std::string typeName() const {
        if (std::holds_alternative<int>(data_)) return "int";
        if (std::holds_alternative<double>(data_)) return "float";
        if (std::holds_alternative<bool>(data_)) return "bool";
        if (std::holds_alternative<std::string>(data_)) return "string";
        return "void";
    }

    std::string toString() const {
        if (auto* i = std::get_if<int>(&data_)) return to_str(*i);
        if (auto* d = std::get_if<double>(&data_)) return to_str(*d);
        if (auto* b = std::get_if<bool>(&data_)) return to_str(*b);
        if (auto* s = std::get_if<std::string>(&data_)) return *s;
        return "";
    }

    int asInt() const {
        if (auto* i = std::get_if<int>(&data_)) return *i;
        if (auto* d = std::get_if<double>(&data_)) return static_cast<int>(*d);
        if (auto* s = std::get_if<std::string>(&data_)) {
            size_t idx = 0;
            try {
                int val = std::stoi(*s, &idx);
                while (idx < s->size() && std::isspace(static_cast<unsigned char>((*s)[idx]))) ++idx;
                if (idx != s->size()) throw std::runtime_error("Invalid integer string: '" + *s + "'");
                return val;
            } catch (const std::invalid_argument&) {
                throw std::runtime_error("Invalid integer string: '" + *s + "'");
            } catch (const std::out_of_range&) {
                throw std::runtime_error("Integer out of range: '" + *s + "'");
            }
        }
        throw std::runtime_error("Cannot convert " + typeName() + " to int");
    }

    double asFloat() const {
        if (auto* d = std::get_if<double>(&data_)) return *d;
        if (auto* i = std::get_if<int>(&data_)) return static_cast<double>(*i);
        if (auto* s = std::get_if<std::string>(&data_)) {
            size_t idx = 0;
            try {
                double val = std::stod(*s, &idx);
                while (idx < s->size() && std::isspace(static_cast<unsigned char>((*s)[idx]))) ++idx;
                if (idx != s->size()) throw std::runtime_error("Invalid float string: '" + *s + "'");
                return val;
            } catch (const std::invalid_argument&) {
                throw std::runtime_error("Invalid float string: '" + *s + "'");
            } catch (const std::out_of_range&) {
                throw std::runtime_error("Float out of range: '" + *s + "'");
            }
        }
        throw std::runtime_error("Cannot convert " + typeName() + " to float");
    }

    bool asBool() const {
        if (auto* b = std::get_if<bool>(&data_)) return *b;
        if (auto* s = std::get_if<std::string>(&data_)) {
            if (*s == "true" || *s == "1") return true;
            if (*s == "false" || *s == "0") return false;
            throw std::runtime_error("Invalid boolean string: '" + *s + "'");
        }
        throw std::runtime_error("Cannot convert " + typeName() + " to bool");
    }

    const Storage& raw() const { return data_; }

    bool operator==(const Any& other) const {
        if (data_.index() == other.data_.index()) {
            return data_ == other.data_;
        }
        if ((std::holds_alternative<int>(data_) || std::holds_alternative<double>(data_)) &&
            (std::holds_alternative<int>(other.data_) || std::holds_alternative<double>(other.data_))) {
            double a = std::holds_alternative<int>(data_) ? static_cast<double>(std::get<int>(data_)) : std::get<double>(data_);
            double b = std::holds_alternative<int>(other.data_) ? static_cast<double>(std::get<int>(other.data_)) : std::get<double>(other.data_);
            return a == b;
        }
        return false;
    }

    bool operator!=(const Any& other) const {
        return !(*this == other);
    }

private:
    Storage data_;
};

inline std::string to_str(const Any& a) {
    return a.toString();
}

} // namespace catherine
