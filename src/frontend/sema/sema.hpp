#pragma once

#include "frontend/ast/ast.hpp"
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace cath {

class SemaError : public std::runtime_error {
public:
    SemaError(const SourceLoc& loc, const std::string& message)
        : std::runtime_error(loc.format() + ": semantic error: " + message), loc_(loc) {}

    const SourceLoc& loc() const { return loc_; }

private:
    SourceLoc loc_;
};

struct FuncSig {
    std::string name;
    TypeRef return_type;
    std::vector<TypeRef> param_types;
    std::string stdlib_module; // empty for user functions
    bool is_private = false;
    std::string cpp_name;      // optional override for C++ emission (e.g. "cath_assert")
};

struct FieldInfo {
    TypeRef type;
    bool is_private = false;
};

struct ClassInfo {
    std::string name;
    std::unordered_map<std::string, FieldInfo> fields;
    std::vector<FuncSig> ctors;
    std::unordered_map<std::string, std::vector<FuncSig>> methods;
};

class SemaContext {
public:
    SemaContext();

    void checkProgram(Program& program);

    const std::unordered_set<std::string>& importedStdlibs() const { return imported_stdlibs_; }
    const std::unordered_map<std::string, ClassInfo>& classes() const { return classes_; }

    // Helpers for REPL rollback/inspection
    bool hasStdlib(const std::string& name) const { return imported_stdlibs_.count(name) > 0; }

private:
    void registerStdlib(const std::string& name, const SourceLoc& loc);
    void registerBuiltinBasic();
    void registerBuiltinCleaning();
    void registerBuiltinMath();
    void registerBuiltinText();
    void registerBuiltinFile();
    void registerBuiltinTime();
    void registerBuiltinRandom();

    void pushScope();
    void popScope();
    void defineVar(const std::string& name, const TypeRef& type, const SourceLoc& loc);
    bool lookupVar(const std::string& name, TypeRef& out_type) const;
    bool lookupVarInCurrentScope(const std::string& name) const;

    void validateType(const TypeRef& type, const SourceLoc& loc, bool allow_void = false) const;
    bool isAssignable(const TypeRef& target, const TypeRef& value) const;

    const FuncSig* resolveOverload(
        const std::vector<FuncSig>& candidates,
        const std::vector<TypeRef>& arg_types,
        const std::string& name,
        const SourceLoc& loc,
        bool check_access,
        const std::string& owner_class) const;

    void collectClassHeader(const ClassDeclStmt& cls);
    void collectFuncHeader(const FuncDeclStmt& fn);

    void checkStmt(Stmt& stmt);
    void checkClassDecl(ClassDeclStmt& cls);
    void checkFuncDecl(FuncDeclStmt& fn);
    void checkBlock(BlockStmt& block, bool push_new_scope = true);
    void checkVarDecl(VarDeclStmt& decl);
    TypeRef checkExpr(Expr& expr);
    TypeRef checkCall(CallExpr& call);
    TypeRef checkMethodCall(MethodCallExpr& call);
    TypeRef checkListMethod(MethodCallExpr& call, const TypeRef& elem_type);

    std::string stdlibHintForSymbol(const std::string& name) const;

    std::unordered_set<std::string> imported_stdlibs_;
    std::unordered_map<std::string, std::vector<FuncSig>> functions_;
    std::unordered_map<std::string, std::pair<TypeRef, std::string>> stdlib_constants_; // name -> (type, module)
    std::unordered_map<std::string, ClassInfo> classes_;
    std::vector<std::unordered_map<std::string, TypeRef>> scopes_;

    std::string current_class_;
    TypeRef current_return_type_ = TypeRef::makeVoid();
    bool in_function_ = false;
    int loop_depth_ = 0;
};

} // namespace cath
