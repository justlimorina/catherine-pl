#pragma once

#include "frontend/ast/ast.hpp"
#include "interpreter/runtime/value.hpp"
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace cath::interp {

struct Binding {
    TypeRef type;
    Value value;
};

using DefaultValueFn = std::function<Value(const TypeRef&)>;

class Environment : public std::enable_shared_from_this<Environment> {
public:
    explicit Environment(std::shared_ptr<Environment> parent = nullptr)
        : parent_(std::move(parent)) {}

    void define(const std::string& name, const TypeRef& type, Value val);
    bool exists(const std::string& name) const;
    Value get(const std::string& name) const;
    Binding* findBinding(const std::string& name);
    void assign(const std::string& name, Value val);
    void clearVar(const std::string& name, const DefaultValueFn& make_default);
    void clearCurrentScope(const DefaultValueFn& make_default);

    std::shared_ptr<Environment> parent() const { return parent_; }

private:
    std::shared_ptr<Environment> parent_;
    std::unordered_map<std::string, Binding> vars_;
    std::vector<std::string> decl_order_;
};

} // namespace cath::interp
