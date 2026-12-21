#pragma once

#include "frontend/ast/ast.hpp"
#include "interpreter/env/env.hpp"
#include "interpreter/runtime/value.hpp"
#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

namespace cath::interp {

class RuntimeError : public std::runtime_error {
public:
    RuntimeError(const SourceLoc& loc, const std::string& message)
        : std::runtime_error(loc.format() + ": runtime error: " + message), loc_(loc) {}

    const SourceLoc& loc() const { return loc_; }

private:
    SourceLoc loc_;
};

class Interpreter {
public:
    explicit Interpreter(std::ostream& out = std::cout, std::istream& in = std::cin, std::ostream& err = std::cerr);

    int runProgram(const Program& program);
    std::optional<int> evalReplProgram(const Program& program);

    std::shared_ptr<Environment> globalEnv() const { return globals_; }

private:
    Value defaultValue(const TypeRef& type);
    std::shared_ptr<ObjectVal> createObject(const std::string& class_name, const std::vector<Value>* ctor_args, const SourceLoc& loc);

    const FuncDeclStmt* pickFuncOverload(const std::vector<const FuncDeclStmt*>& cands, const std::vector<Value>& args, const std::string& name, const SourceLoc& loc) const;
    const ClassCtor* pickCtorOverload(const std::vector<const ClassCtor*>& cands, const std::vector<Value>& args, const std::string& name, const SourceLoc& loc) const;
    const ClassMethod* pickMethodOverload(const std::vector<const ClassMethod*>& cands, const std::vector<Value>& args, const std::string& name, const SourceLoc& loc) const;

    void registerDeclarations(const Program& program);
    void execStmt(const Stmt& stmt, const std::shared_ptr<Environment>& env, const std::shared_ptr<ObjectVal>& self);
    void execBlock(const BlockStmt& block, const std::shared_ptr<Environment>& env, const std::shared_ptr<ObjectVal>& self, bool push_scope);
    Value evalExpr(const Expr& expr, const std::shared_ptr<Environment>& env, const std::shared_ptr<ObjectVal>& self);
    Value invokeFunc(const FuncDeclStmt& fn, const std::vector<Value>& args);
    Value invokeMethod(const ClassMethod& method, const std::shared_ptr<ObjectVal>& self, const std::vector<Value>& args);

    std::ostream& out_;
    std::istream& in_;
    std::ostream& err_;
    std::shared_ptr<Environment> globals_;
    std::unordered_map<std::string, const ClassDeclStmt*> classes_;
    std::unordered_map<std::string, std::vector<const FuncDeclStmt*>> functions_;
    // Retain programs passed across REPL turns so raw pointers stay valid.
    std::vector<const Program*> retained_programs_;
};

} // namespace cath::interp
