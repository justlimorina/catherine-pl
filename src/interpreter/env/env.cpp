#include "interpreter/env/env.hpp"
#include <stdexcept>

namespace cath::interp {

void Environment::define(const std::string& name, const TypeRef& type, Value val) {
    if (!vars_.count(name)) {
        decl_order_.push_back(name);
    }
    vars_[name] = Binding{type, std::move(val)};
}

bool Environment::exists(const std::string& name) const {
    if (vars_.count(name)) {
        return true;
    }
    return parent_ ? parent_->exists(name) : false;
}

Binding* Environment::findBinding(const std::string& name) {
    auto it = vars_.find(name);
    if (it != vars_.end()) {
        return &it->second;
    }
    return parent_ ? parent_->findBinding(name) : nullptr;
}

Value Environment::get(const std::string& name) const {
    auto it = vars_.find(name);
    if (it != vars_.end()) {
        return it->second.value;
    }
    if (parent_) {
        return parent_->get(name);
    }
    throw std::runtime_error("undefined variable '" + name + "'");
}

void Environment::assign(const std::string& name, Value val) {
    Binding* b = findBinding(name);
    if (!b) {
        throw std::runtime_error("undefined variable '" + name + "'");
    }
    if (b->type.kind == TypeRef::Kind::Float && std::holds_alternative<int>(val)) {
        b->value = static_cast<double>(std::get<int>(val));
    } else {
        b->value = std::move(val);
    }
}

void Environment::clearVar(const std::string& name, const DefaultValueFn& make_default) {
    Binding* b = findBinding(name);
    if (!b) {
        throw std::runtime_error("undefined variable '" + name + "'");
    }
    b->value = make_default(b->type);
}

void Environment::clearCurrentScope(const DefaultValueFn& make_default) {
    for (const auto& name : decl_order_) {
        auto it = vars_.find(name);
        if (it != vars_.end()) {
            it->second.value = make_default(it->second.type);
        }
    }
}

} // namespace cath::interp
