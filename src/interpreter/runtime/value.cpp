#include "interpreter/runtime/value.hpp"
#include <catherine/runtime.hpp>
#include <stdexcept>

namespace cath::interp {

std::string valueToString(const Value& v) {
    if (std::holds_alternative<std::monostate>(v)) {
        return "";
    }
    if (auto* i = std::get_if<int>(&v)) {
        return catherine::to_str(*i);
    }
    if (auto* d = std::get_if<double>(&v)) {
        return catherine::to_str(*d);
    }
    if (auto* b = std::get_if<bool>(&v)) {
        return catherine::to_str(*b);
    }
    if (auto* s = std::get_if<std::string>(&v)) {
        return *s;
    }
    if (auto* l = std::get_if<std::shared_ptr<ListVal>>(&v)) {
        std::string out = "[";
        if (*l) {
            for (size_t i = 0; i < (*l)->items.size(); ++i) {
                if (i > 0) out += ", ";
                out += valueToString((*l)->items[i]);
            }
        }
        out += "]";
        return out;
    }
    if (auto* o = std::get_if<std::shared_ptr<ObjectVal>>(&v)) {
        return (*o) ? ("<" + (*o)->class_name + ">") : "<null>";
    }
    return "";
}

double valueAsDouble(const Value& v) {
    if (auto* i = std::get_if<int>(&v)) {
        return static_cast<double>(*i);
    }
    if (auto* d = std::get_if<double>(&v)) {
        return *d;
    }
    throw std::runtime_error("expected numeric value");
}

bool valueEquals(const Value& a, const Value& b) {
    if (a.index() == b.index()) {
        if (std::holds_alternative<std::monostate>(a)) return true;
        if (std::holds_alternative<int>(a)) return std::get<int>(a) == std::get<int>(b);
        if (std::holds_alternative<double>(a)) return std::get<double>(a) == std::get<double>(b);
        if (std::holds_alternative<bool>(a)) return std::get<bool>(a) == std::get<bool>(b);
        if (std::holds_alternative<std::string>(a)) return std::get<std::string>(a) == std::get<std::string>(b);
        if (std::holds_alternative<std::shared_ptr<ListVal>>(a)) {
            auto la = std::get<std::shared_ptr<ListVal>>(a);
            auto lb = std::get<std::shared_ptr<ListVal>>(b);
            if (!la || !lb) return la == lb;
            if (la->items.size() != lb->items.size()) return false;
            for (size_t i = 0; i < la->items.size(); ++i) {
                if (!valueEquals(la->items[i], lb->items[i])) return false;
            }
            return true;
        }
        if (std::holds_alternative<std::shared_ptr<ObjectVal>>(a)) {
            return std::get<std::shared_ptr<ObjectVal>>(a) == std::get<std::shared_ptr<ObjectVal>>(b);
        }
    }
    if ((std::holds_alternative<int>(a) || std::holds_alternative<double>(a)) &&
        (std::holds_alternative<int>(b) || std::holds_alternative<double>(b))) {
        return valueAsDouble(a) == valueAsDouble(b);
    }
    return false;
}

std::string valueTypeName(const Value& v) {
    if (std::holds_alternative<int>(v)) return "int";
    if (std::holds_alternative<double>(v)) return "float";
    if (std::holds_alternative<bool>(v)) return "bool";
    if (std::holds_alternative<std::string>(v)) return "string";
    if (std::holds_alternative<std::shared_ptr<ListVal>>(v)) return "list";
    if (auto* o = std::get_if<std::shared_ptr<ObjectVal>>(&v)) {
        return (*o) ? (*o)->class_name : "void";
    }
    return "void";
}

TypeRef valueType(const Value& v) {
    if (std::holds_alternative<int>(v)) return TypeRef::makeInt();
    if (std::holds_alternative<double>(v)) return TypeRef::makeFloat();
    if (std::holds_alternative<bool>(v)) return TypeRef::makeBool();
    if (std::holds_alternative<std::string>(v)) return TypeRef::makeString();
    if (auto* l = std::get_if<std::shared_ptr<ListVal>>(&v)) {
        return TypeRef::makeList(*l ? (*l)->elem_type : TypeRef::makeUnknown());
    }
    if (auto* o = std::get_if<std::shared_ptr<ObjectVal>>(&v)) {
        return TypeRef::makeClass(*o ? (*o)->class_name : "");
    }
    return TypeRef::makeVoid();
}

} // namespace cath::interp
