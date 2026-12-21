#pragma once

#include "frontend/ast/ast.hpp"
#include <memory>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

namespace cath::interp {

struct ListVal;
struct ObjectVal;

using Value = std::variant<
    std::monostate,
    int,
    double,
    bool,
    std::string,
    std::shared_ptr<ListVal>,
    std::shared_ptr<ObjectVal>>;

struct ListVal {
    TypeRef elem_type;
    std::vector<Value> items;
};

struct ObjectVal {
    std::string class_name;
    std::unordered_map<std::string, Value> fields;
};

std::string valueToString(const Value& v);
std::string valueTypeName(const Value& v);
bool valueEquals(const Value& a, const Value& b);
double valueAsDouble(const Value& v);
TypeRef valueType(const Value& v);

} // namespace cath::interp
