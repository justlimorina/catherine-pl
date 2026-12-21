#pragma once

#include "frontend/ast/ast.hpp"
#include <string>
#include <unordered_set>
#include <vector>

namespace cath::compiler {

class CppCodegen {
public:
    std::string generate(const Program& program, const std::unordered_set<std::string>& imported_stdlibs);

private:
    std::string emitType(const TypeRef& type) const;
    std::string escapeString(const std::string& s) const;
    std::string indent() const;

    void emitClassDecl(const ClassDeclStmt& cls, std::string& out);
    void emitFuncDecl(const FuncDeclStmt& fn, std::string& out);
    void emitStmt(const Stmt& stmt, std::string& out, bool in_main);
    void emitBlock(const BlockStmt& block, std::string& out, bool in_main, bool push_scope = true);
    void emitVarDecl(const VarDeclStmt& decl, std::string& out, bool is_top_level_init_only);
    std::string emitExpr(const Expr& expr);

    void pushScope();
    void popScope();
    void recordVar(const std::string& name);

    int indent_level_ = 0;
    std::vector<std::vector<std::string>> scope_vars_;
    std::unordered_set<std::string> imported_stdlibs_;
};

} // namespace cath::compiler
