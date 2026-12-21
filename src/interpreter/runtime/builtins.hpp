#pragma once

#include "interpreter/runtime/value.hpp"
#include <iostream>
#include <string>
#include <vector>

namespace cath::interp {

struct EndSignal {
    int code = 0;
};

struct ReturnSignal {
    Value value;
};

struct BreakSignal {};

struct ContinueSignal {};

bool isStdlibConstant(const std::string& module, const std::string& name, Value& out);

Value callStdlibFunction(
    const std::string& module,
    const std::string& name,
    const std::vector<Value>& args,
    std::ostream& out,
    std::istream& in,
    std::ostream& err);

Value callListMethod(
    const std::shared_ptr<ListVal>& list,
    const std::string& method,
    const std::vector<Value>& args);

} // namespace cath::interp
