#pragma once

#include "frontend/ast/ast.hpp"
#include "frontend/lexer/token.hpp"
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <vector>

namespace cath {

class ParseError : public std::runtime_error {
public:
    ParseError(const SourceLoc& loc, const std::string& message)
        : std::runtime_error(loc.format() + ": parse error: " + message), loc_(loc) {}

    const SourceLoc& loc() const { return loc_; }

private:
    SourceLoc loc_;
};

class Parser {
public:
    explicit Parser(std::vector<Token> tokens);

    Program parseProgram();

private:
    const Token& peek(size_t offset = 0) const;
    const Token& previous() const;
    bool isAtEnd() const;
    bool check(TokenKind kind) const;
    bool match(TokenKind kind);
    const Token& advance();
    const Token& expect(TokenKind kind, const std::string& message);

    bool isBuiltinTypeStart(size_t offset = 0) const;
    bool looksLikeTypeAndVarDecl() const;
    bool looksLikeFuncDecl() const;
    TypeRef parseType();

    StmtPtr parseTopLevelStmt();
    StmtPtr parseStmt();
    StmtPtr parseLibImport();
    StmtPtr parseClassDecl();
    StmtPtr parseFuncDecl(TypeRef ret_type, const std::string& name, const SourceLoc& loc);
    StmtPtr parseVarDecl(TypeRef type, const SourceLoc& loc, bool consume_semicolon = true);
    StmtPtr parseEchoStmt();
    StmtPtr parseInputStmt();
    StmtPtr parseClearStmt();
    StmtPtr parseClsStmt();
    StmtPtr parseEndStmt();
    StmtPtr parseReturnStmt();
    StmtPtr parseIfStmt();
    StmtPtr parseWhileStmt();
    StmtPtr parseForStmt();
    std::unique_ptr<BlockStmt> parseBlock();

    ExprPtr parseExpr(bool allow_pipe = false);
    ExprPtr parseAssign();
    ExprPtr parseOr();
    ExprPtr parseAnd();
    ExprPtr parseEquality();
    ExprPtr parseComparison();
    ExprPtr parseTerm();
    ExprPtr parseFactor();
    ExprPtr parseUnary();
    ExprPtr parsePostfix();
    ExprPtr parsePrimary();
    ExprPtr parseInterpString();

    std::vector<Param> parseParamList();
    std::vector<ExprPtr> parseArgList(TokenKind end_token);

    std::vector<Token> tokens_;
    size_t pos_ = 0;
};

Program parseSource(const std::string& source, const std::string& filename = "<input>");
bool isCoreCppStdlib(const std::string& name);
std::string resolveStdlibDir(const std::string& exe_dir = "", const std::string& source_file = "");
Program expandStdlibImports(Program prog, const std::string& exe_dir = "");
Program loadProgramWithImports(const std::string& filepath, const std::string& exe_dir = "");

} // namespace cath
