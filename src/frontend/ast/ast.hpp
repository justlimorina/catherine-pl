#pragma once

#include "frontend/lexer/token.hpp"
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace cath {

struct TypeRef {
    enum class Kind {
        Unknown,
        Int,
        Float,
        Bool,
        String,
        Void,
        List,
        Any,
        Class,
    };

    Kind kind = Kind::Unknown;
    std::string name; // class name for Kind::Class
    std::shared_ptr<TypeRef> elem_type; // for Kind::List

    static TypeRef makeInt() { return {Kind::Int, "int", nullptr}; }
    static TypeRef makeFloat() { return {Kind::Float, "float", nullptr}; }
    static TypeRef makeBool() { return {Kind::Bool, "bool", nullptr}; }
    static TypeRef makeString() { return {Kind::String, "string", nullptr}; }
    static TypeRef makeVoid() { return {Kind::Void, "void", nullptr}; }
    static TypeRef makeAny() { return {Kind::Any, "any", nullptr}; }
    static TypeRef makeUnknown() { return {Kind::Unknown, "", nullptr}; }
    static TypeRef makeClass(std::string cname) { return {Kind::Class, std::move(cname), nullptr}; }
    static TypeRef makeList(TypeRef elem) {
        return {Kind::List, "list", std::make_shared<TypeRef>(std::move(elem))};
    }

    bool equals(const TypeRef& other) const {
        if (kind != other.kind) {
            return false;
        }
        if (kind == Kind::Class) {
            return name == other.name;
        }
        if (kind == Kind::List) {
            if (!elem_type || !other.elem_type) {
                return elem_type == other.elem_type;
            }
            return elem_type->equals(*other.elem_type);
        }
        return true;
    }

    std::string toString() const {
        switch (kind) {
            case Kind::Int: return "int";
            case Kind::Float: return "float";
            case Kind::Bool: return "bool";
            case Kind::String: return "string";
            case Kind::Void: return "void";
            case Kind::Any: return "any";
            case Kind::List: return "list<" + (elem_type ? elem_type->toString() : "?") + ">";
            case Kind::Class: return name;
            case Kind::Unknown: return "<unknown>";
        }
        return "<unknown>";
    }

    bool isNumeric() const { return kind == Kind::Int || kind == Kind::Float; }
    bool isVoid() const { return kind == Kind::Void; }
    bool isUnknown() const { return kind == Kind::Unknown; }
};

struct Param {
    TypeRef type;
    std::string name;
    SourceLoc loc;
};

struct Expr {
    SourceLoc loc;
    TypeRef inferred_type;
    virtual ~Expr() = default;
};

using ExprPtr = std::unique_ptr<Expr>;

struct IntLitExpr : Expr {
    int value = 0;
};

struct FloatLitExpr : Expr {
    double value = 0.0;
};

struct BoolLitExpr : Expr {
    bool value = false;
};

struct StringLitExpr : Expr {
    std::string value;
};

struct InterpPart {
    bool is_expr = false;
    std::string literal;
    ExprPtr expr;
};

struct InterpStringExpr : Expr {
    std::vector<InterpPart> parts;
};

struct CondPipeExpr : Expr {
    ExprPtr cond;
    ExprPtr true_expr;
    ExprPtr false_expr;
};

struct IdentExpr : Expr {
    std::string name;
    // Filled by sema
    std::string resolved_stdlib_module; // e.g. "math" for PI/E
    bool is_class_field = false;
    bool is_type_literal = false;       // e.g. `Person` in `check(x) == Person`
};

struct TypeLitExpr : Expr {
    TypeRef type;
};

struct ListLitExpr : Expr {
    std::vector<ExprPtr> elements;
    TypeRef elem_type = TypeRef::makeUnknown(); // filled by sema
};

struct IndexExpr : Expr {
    ExprPtr object;
    ExprPtr index;
};

struct UpdateExpr : Expr {
    std::string op; // "++" or "--"
    bool is_prefix = false;
    ExprPtr target;
};

struct UnaryExpr : Expr {
    std::string op; // "-", "!"
    ExprPtr operand;
};

struct BinaryExpr : Expr {
    std::string op;
    ExprPtr left;
    ExprPtr right;
};

struct AssignExpr : Expr {
    std::string op = "="; // "=", "+=", "-=", "*=", "/=", "%="
    ExprPtr target; // IdentExpr or MemberExpr
    ExprPtr value;
};

struct CallExpr : Expr {
    std::string callee_name;
    std::vector<ExprPtr> args;
    // Filled by sema
    std::string resolved_stdlib_module; // e.g. "basic", "math", "text", "cleaning", "file", "time", "random"
    std::string resolved_cpp_name;      // e.g. "cath_assert" for "assert"
    bool is_implicit_method = false;    // calling a method on `this` inside a class
};

struct MemberExpr : Expr {
    ExprPtr object;
    std::string member;
};

struct MethodCallExpr : Expr {
    ExprPtr object;
    std::string method;
    std::vector<ExprPtr> args;
    // Filled by sema
    bool is_list_method = false;
};

struct Stmt {
    SourceLoc loc;
    virtual ~Stmt() = default;
};

using StmtPtr = std::unique_ptr<Stmt>;

struct LibImportStmt : Stmt {
    bool is_user_lib = false;
    std::string name;
};

struct VarDeclarator {
    std::string name;
    SourceLoc loc;
    ExprPtr init_expr;
    std::vector<ExprPtr> ctor_args;
    bool has_ctor_args = false;
};

struct VarDeclStmt : Stmt {
    TypeRef type;
    std::vector<VarDeclarator> decls;
};

struct EchoStmt : Stmt {
    bool no_newline = false;
    ExprPtr expr;
};

struct InputStmt : Stmt {
    ExprPtr prompt;               // nullable
    std::vector<ExprPtr> targets; // IdentExpr, MemberExpr, or IndexExpr
};

struct ClearStmt : Stmt {
    bool clear_all = false;
    std::vector<std::string> targets;
};

struct ClsStmt : Stmt {};

struct EndStmt : Stmt {
    ExprPtr code; // nullable -> default 0
};

struct ReturnStmt : Stmt {
    ExprPtr value; // nullable
};

struct BreakStmt : Stmt {};

struct ContinueStmt : Stmt {};

struct BlockStmt : Stmt {
    std::vector<StmtPtr> stmts;
};

struct IfStmt : Stmt {
    ExprPtr cond;
    std::unique_ptr<BlockStmt> then_branch;
    StmtPtr else_branch; // BlockStmt or IfStmt or nullptr
};

struct WhileStmt : Stmt {
    ExprPtr cond;
    std::unique_ptr<BlockStmt> body;
};

struct ForStmt : Stmt {
    StmtPtr init; // VarDeclStmt or ExprStmt or nullptr
    ExprPtr cond; // nullable
    ExprPtr step; // nullable
    std::unique_ptr<BlockStmt> body;
};

struct ForEachStmt : Stmt {
    TypeRef elem_type;
    std::string var_name;
    SourceLoc var_loc;
    ExprPtr iterable;
    std::unique_ptr<BlockStmt> body;
};

struct ExprStmt : Stmt {
    ExprPtr expr;
};

struct FuncDeclStmt : Stmt {
    TypeRef return_type;
    std::string name;
    std::vector<Param> params;
    std::unique_ptr<BlockStmt> body;
};

struct ClassField {
    bool is_private = false;
    TypeRef type;
    std::string name;
    SourceLoc loc;
    ExprPtr init_expr; // nullable
};

struct ClassCtor {
    bool is_private = false;
    std::string name;
    std::vector<Param> params;
    std::unique_ptr<BlockStmt> body;
    SourceLoc loc;
};

struct ClassMethod {
    bool is_private = false;
    TypeRef return_type;
    std::string name;
    std::vector<Param> params;
    std::unique_ptr<BlockStmt> body;
    SourceLoc loc;
};

struct ClassDeclStmt : Stmt {
    std::string name;
    std::vector<ClassField> fields;
    std::vector<ClassCtor> ctors;
    std::vector<ClassMethod> methods;
};

struct Program {
    std::vector<StmtPtr> stmts;
};

} // namespace cath
