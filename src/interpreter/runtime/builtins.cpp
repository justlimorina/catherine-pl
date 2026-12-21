#include "interpreter/runtime/builtins.hpp"
#include <catherine/basic.hpp>
#include <catherine/file.hpp>
#include <catherine/math.hpp>
#include <catherine/random.hpp>
#include <catherine/text.hpp>
#include <catherine/time.hpp>
#include <algorithm>
#include <stdexcept>

namespace cath::interp {

bool isStdlibConstant(const std::string& module, const std::string& name, Value& out) {
    if (module == "math") {
        if (name == "PI") {
            out = catherine::math::PI;
            return true;
        }
        if (name == "E") {
            out = catherine::math::E;
            return true;
        }
    }
    return false;
}

Value callStdlibFunction(
    const std::string& module,
    const std::string& name,
    const std::vector<Value>& args,
    std::ostream& out,
    std::istream& in,
    std::ostream& err) {
    if (module == "basic") {
        if (name == "read") {
            if (!args.empty()) {
                out << valueToString(args[0]) << std::flush;
            }
            std::string line;
            std::getline(in, line);
            return line;
        }
        if (name == "readInt") {
            if (!args.empty()) {
                out << valueToString(args[0]) << std::flush;
            }
            std::string line;
            std::getline(in, line);
            return catherine::basic::toInt(line);
        }
        if (name == "readFloat") {
            if (!args.empty()) {
                out << valueToString(args[0]) << std::flush;
            }
            std::string line;
            std::getline(in, line);
            return catherine::basic::toFloat(line);
        }
        if (name == "readBool") {
            if (!args.empty()) {
                out << valueToString(args[0]) << std::flush;
            }
            std::string line;
            std::getline(in, line);
            return catherine::basic::toBool(line);
        }
        if (name == "echoErr") {
            err << valueToString(args[0]) << '\n';
            return std::monostate{};
        }
        if (name == "assert") {
            bool cond = std::get<bool>(args[0]);
            if (args.size() >= 2) {
                catherine::basic::cath_assert(cond, std::get<std::string>(args[1]));
            } else {
                catherine::basic::cath_assert(cond);
            }
            return std::monostate{};
        }
        if (name == "check") {
            if (args.size() == 1) {
                return valueTypeName(args[0]);
            }
            return valueTypeName(args[0]) == std::get<std::string>(args[1]);
        }
        if (name == "toInt") {
            if (auto* s = std::get_if<std::string>(&args[0])) {
                return catherine::basic::toInt(*s);
            }
            if (auto* d = std::get_if<double>(&args[0])) {
                return catherine::basic::toInt(*d);
            }
            return std::get<int>(args[0]);
        }
        if (name == "toFloat") {
            if (auto* s = std::get_if<std::string>(&args[0])) {
                return catherine::basic::toFloat(*s);
            }
            if (auto* i = std::get_if<int>(&args[0])) {
                return catherine::basic::toFloat(*i);
            }
            return std::get<double>(args[0]);
        }
        if (name == "toString") {
            return valueToString(args[0]);
        }
        if (name == "toBool") {
            if (auto* b = std::get_if<bool>(&args[0])) {
                return *b;
            }
            return catherine::basic::toBool(std::get<std::string>(args[0]));
        }
    }

    if (module == "cleaning") {
        if (name == "cls") {
            out << "\033[2J\033[H" << std::flush;
            return std::monostate{};
        }
        if (name == "end") {
            int code = args.empty() ? 0 : std::get<int>(args[0]);
            throw EndSignal{code};
        }
    }

    if (module == "math") {
        if (name == "abs") {
            if (auto* i = std::get_if<int>(&args[0])) {
                return catherine::math::abs(*i);
            }
            return catherine::math::abs(valueAsDouble(args[0]));
        }
        if (name == "min") {
            if (std::holds_alternative<int>(args[0]) && std::holds_alternative<int>(args[1])) {
                return catherine::math::min(std::get<int>(args[0]), std::get<int>(args[1]));
            }
            return catherine::math::min(valueAsDouble(args[0]), valueAsDouble(args[1]));
        }
        if (name == "max") {
            if (std::holds_alternative<int>(args[0]) && std::holds_alternative<int>(args[1])) {
                return catherine::math::max(std::get<int>(args[0]), std::get<int>(args[1]));
            }
            return catherine::math::max(valueAsDouble(args[0]), valueAsDouble(args[1]));
        }
        if (name == "pow") {
            return catherine::math::pow(valueAsDouble(args[0]), valueAsDouble(args[1]));
        }
        if (name == "sqrt") {
            return catherine::math::sqrt(valueAsDouble(args[0]));
        }
        if (name == "cbrt") {
            return catherine::math::cbrt(valueAsDouble(args[0]));
        }
        if (name == "hypot") {
            return catherine::math::hypot(valueAsDouble(args[0]), valueAsDouble(args[1]));
        }
        if (name == "floor") {
            return catherine::math::floor(valueAsDouble(args[0]));
        }
        if (name == "ceil") {
            return catherine::math::ceil(valueAsDouble(args[0]));
        }
        if (name == "round") {
            return catherine::math::round(valueAsDouble(args[0]));
        }
        if (name == "sin") return catherine::math::sin(valueAsDouble(args[0]));
        if (name == "cos") return catherine::math::cos(valueAsDouble(args[0]));
        if (name == "tan") return catherine::math::tan(valueAsDouble(args[0]));
        if (name == "asin") return catherine::math::asin(valueAsDouble(args[0]));
        if (name == "acos") return catherine::math::acos(valueAsDouble(args[0]));
        if (name == "atan") return catherine::math::atan(valueAsDouble(args[0]));
        if (name == "atan2") return catherine::math::atan2(valueAsDouble(args[0]), valueAsDouble(args[1]));
        if (name == "toRad") return catherine::math::toRad(valueAsDouble(args[0]));
        if (name == "toDeg") return catherine::math::toDeg(valueAsDouble(args[0]));
        if (name == "log") return catherine::math::log(valueAsDouble(args[0]));
        if (name == "log10") return catherine::math::log10(valueAsDouble(args[0]));
        if (name == "log2") return catherine::math::log2(valueAsDouble(args[0]));
        if (name == "exp") return catherine::math::exp(valueAsDouble(args[0]));
        if (name == "clamp") {
            if (std::holds_alternative<int>(args[0]) &&
                std::holds_alternative<int>(args[1]) &&
                std::holds_alternative<int>(args[2])) {
                return catherine::math::clamp(std::get<int>(args[0]), std::get<int>(args[1]), std::get<int>(args[2]));
            }
            return catherine::math::clamp(valueAsDouble(args[0]), valueAsDouble(args[1]), valueAsDouble(args[2]));
        }
        if (name == "sign") {
            if (auto* i = std::get_if<int>(&args[0])) {
                return catherine::math::sign(*i);
            }
            return catherine::math::sign(valueAsDouble(args[0]));
        }
        if (name == "gcd") {
            return catherine::math::gcd(std::get<int>(args[0]), std::get<int>(args[1]));
        }
        if (name == "lcm") {
            return catherine::math::lcm(std::get<int>(args[0]), std::get<int>(args[1]));
        }
    }

    if (module == "text") {
        if (name == "len") {
            return catherine::text::len(std::get<std::string>(args[0]));
        }
        if (name == "isEmpty") {
            return catherine::text::isEmpty(std::get<std::string>(args[0]));
        }
        if (name == "contains") {
            return catherine::text::contains(std::get<std::string>(args[0]), std::get<std::string>(args[1]));
        }
        if (name == "indexOf") {
            return catherine::text::indexOf(std::get<std::string>(args[0]), std::get<std::string>(args[1]));
        }
        if (name == "lastIndexOf") {
            return catherine::text::lastIndexOf(std::get<std::string>(args[0]), std::get<std::string>(args[1]));
        }
        if (name == "startsWith") {
            return catherine::text::startsWith(std::get<std::string>(args[0]), std::get<std::string>(args[1]));
        }
        if (name == "endsWith") {
            return catherine::text::endsWith(std::get<std::string>(args[0]), std::get<std::string>(args[1]));
        }
        if (name == "charAt") {
            return catherine::text::charAt(std::get<std::string>(args[0]), std::get<int>(args[1]));
        }
        if (name == "upper") {
            return catherine::text::upper(std::get<std::string>(args[0]));
        }
        if (name == "lower") {
            return catherine::text::lower(std::get<std::string>(args[0]));
        }
        if (name == "trimStart") {
            return catherine::text::trimStart(std::get<std::string>(args[0]));
        }
        if (name == "trimEnd") {
            return catherine::text::trimEnd(std::get<std::string>(args[0]));
        }
        if (name == "trim") {
            return catherine::text::trim(std::get<std::string>(args[0]));
        }
        if (name == "replace") {
            return catherine::text::replace(
                std::get<std::string>(args[0]),
                std::get<std::string>(args[1]),
                std::get<std::string>(args[2]));
        }
        if (name == "sub") {
            return catherine::text::sub(
                std::get<std::string>(args[0]),
                std::get<int>(args[1]),
                std::get<int>(args[2]));
        }
        if (name == "reverse") {
            return catherine::text::reverse(std::get<std::string>(args[0]));
        }
        if (name == "repeat") {
            return catherine::text::repeat(std::get<std::string>(args[0]), std::get<int>(args[1]));
        }
        if (name == "isDigit") {
            return catherine::text::isDigit(std::get<std::string>(args[0]));
        }
        if (name == "isAlpha") {
            return catherine::text::isAlpha(std::get<std::string>(args[0]));
        }
        if (name == "split") {
            auto raw_list = catherine::text::split(
                std::get<std::string>(args[0]),
                std::get<std::string>(args[1]));
            auto list = std::make_shared<ListVal>();
            list->elem_type = TypeRef::makeString();
            for (const auto& s : raw_list.raw()) {
                list->items.emplace_back(s);
            }
            return list;
        }
        if (name == "join") {
            auto list = std::get<std::shared_ptr<ListVal>>(args[0]);
            catherine::List<std::string> converted;
            if (list) {
                for (const auto& item : list->items) {
                    converted.push(std::get<std::string>(item));
                }
            }
            return catherine::text::join(converted, std::get<std::string>(args[1]));
        }
    }

    if (module == "file") {
        if (name == "readFile") {
            return catherine::file::readFile(std::get<std::string>(args[0]));
        }
        if (name == "writeFile") {
            catherine::file::writeFile(std::get<std::string>(args[0]), std::get<std::string>(args[1]));
            return std::monostate{};
        }
        if (name == "appendFile") {
            catherine::file::appendFile(std::get<std::string>(args[0]), std::get<std::string>(args[1]));
            return std::monostate{};
        }
        if (name == "fileExists") {
            return catherine::file::fileExists(std::get<std::string>(args[0]));
        }
        if (name == "deleteFile") {
            return catherine::file::deleteFile(std::get<std::string>(args[0]));
        }
    }

    if (module == "time") {
        if (name == "sleep") {
            catherine::time::sleep(std::get<int>(args[0]));
            return std::monostate{};
        }
        if (name == "nowMs") {
            return catherine::time::nowMs();
        }
        if (name == "nowSec") {
            return catherine::time::nowSec();
        }
    }

    if (module == "random") {
        if (name == "seed") {
            catherine::random::seed(std::get<int>(args[0]));
            return std::monostate{};
        }
        if (name == "randInt") {
            return catherine::random::randInt(std::get<int>(args[0]), std::get<int>(args[1]));
        }
        if (name == "randFloat") {
            return catherine::random::randFloat();
        }
    }

    throw std::runtime_error("unknown stdlib function '" + module + "::" + name + "'");
}

Value callListMethod(
    const std::shared_ptr<ListVal>& list,
    const std::string& method,
    const std::vector<Value>& args) {
    if (!list) {
        throw std::runtime_error("list is null");
    }
    auto promote = [&](Value item) {
        if (list->elem_type.kind == TypeRef::Kind::Float && std::holds_alternative<int>(item)) {
            item = static_cast<double>(std::get<int>(item));
        }
        return item;
    };

    if (method == "len") {
        return static_cast<int>(list->items.size());
    }
    if (method == "isEmpty") {
        return list->items.empty();
    }
    if (method == "push") {
        list->items.push_back(promote(args[0]));
        return std::monostate{};
    }
    if (method == "pop") {
        if (list->items.empty()) {
            throw std::runtime_error("pop() called on empty list");
        }
        Value v = list->items.back();
        list->items.pop_back();
        return v;
    }
    if (method == "get") {
        int idx = std::get<int>(args[0]);
        if (idx < 0 || idx >= static_cast<int>(list->items.size())) {
            throw std::runtime_error("list index out of bounds: " + std::to_string(idx));
        }
        return list->items[static_cast<size_t>(idx)];
    }
    if (method == "set") {
        int idx = std::get<int>(args[0]);
        if (idx < 0 || idx >= static_cast<int>(list->items.size())) {
            throw std::runtime_error("list index out of bounds: " + std::to_string(idx));
        }
        list->items[static_cast<size_t>(idx)] = promote(args[1]);
        return std::monostate{};
    }
    if (method == "contains") {
        for (const auto& item : list->items) {
            if (valueEquals(item, args[0])) {
                return true;
            }
        }
        return false;
    }
    if (method == "indexOf") {
        for (size_t i = 0; i < list->items.size(); ++i) {
            if (valueEquals(list->items[i], args[0])) {
                return static_cast<int>(i);
            }
        }
        return -1;
    }
    if (method == "insert") {
        int idx = std::get<int>(args[0]);
        if (idx < 0 || idx > static_cast<int>(list->items.size())) {
            throw std::runtime_error("list insert index out of bounds: " + std::to_string(idx));
        }
        list->items.insert(list->items.begin() + idx, promote(args[1]));
        return std::monostate{};
    }
    if (method == "remove") {
        for (size_t i = 0; i < list->items.size(); ++i) {
            if (valueEquals(list->items[i], args[0])) {
                list->items.erase(list->items.begin() + static_cast<ptrdiff_t>(i));
                return true;
            }
        }
        return false;
    }
    if (method == "removeAt") {
        int idx = std::get<int>(args[0]);
        if (idx < 0 || idx >= static_cast<int>(list->items.size())) {
            throw std::runtime_error("list index out of bounds: " + std::to_string(idx));
        }
        list->items.erase(list->items.begin() + idx);
        return std::monostate{};
    }
    if (method == "first") {
        if (list->items.empty()) {
            throw std::runtime_error("first() called on empty list");
        }
        return list->items.front();
    }
    if (method == "last") {
        if (list->items.empty()) {
            throw std::runtime_error("last() called on empty list");
        }
        return list->items.back();
    }
    if (method == "reverse") {
        std::reverse(list->items.begin(), list->items.end());
        return std::monostate{};
    }
    if (method == "sort") {
        std::sort(list->items.begin(), list->items.end(), [&](const Value& a, const Value& b) {
            switch (list->elem_type.kind) {
                case TypeRef::Kind::Int:
                    return std::get<int>(a) < std::get<int>(b);
                case TypeRef::Kind::Float:
                    return valueAsDouble(a) < valueAsDouble(b);
                case TypeRef::Kind::Bool:
                    return std::get<bool>(a) < std::get<bool>(b);
                case TypeRef::Kind::String:
                    return std::get<std::string>(a) < std::get<std::string>(b);
                default:
                    throw std::runtime_error("list.sort() requires primitive element type");
            }
        });
        return std::monostate{};
    }
    if (method == "slice") {
        int start = std::get<int>(args[0]);
        int count = std::get<int>(args[1]);
        auto out = std::make_shared<ListVal>();
        out->elem_type = list->elem_type;
        if (count <= 0 || start >= static_cast<int>(list->items.size())) {
            return out;
        }
        if (start < 0) {
            count += start;
            start = 0;
            if (count <= 0) {
                return out;
            }
        }
        int end = std::min(static_cast<int>(list->items.size()), start + count);
        for (int i = start; i < end; ++i) {
            out->items.push_back(list->items[static_cast<size_t>(i)]);
        }
        return out;
    }
    if (method == "clear") {
        list->items.clear();
        return std::monostate{};
    }
    throw std::runtime_error("unknown list method '" + method + "'");
}

} // namespace cath::interp
