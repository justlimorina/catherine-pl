#include "frontend/parser/parser.hpp"
#include "frontend/lexer/lexer.hpp"
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace cath {

Parser::Parser(std::vector<Token> tokens) : tokens_(std::move(tokens)) {}

const Token& Parser::peek(size_t offset) const {
    size_t idx = pos_ + offset;
    if (idx >= tokens_.size()) {
        return tokens_.back();
    }
    return tokens_[idx];
}

const Token& Parser::previous() const {
    return tokens_[pos_ > 0 ? pos_ - 1 : 0];
}

bool Parser::isAtEnd() const {
    return peek().kind == TokenKind::Eof;
}

bool Parser::check(TokenKind kind) const {
    return peek().kind == kind;
}

bool Parser::match(TokenKind kind) {
    if (check(kind)) {
        advance();
        return true;
    }
    return false;
}

const Token& Parser::advance() {
    if (!isAtEnd()) {
        ++pos_;
    }
    return previous();
}

const Token& Parser::expect(TokenKind kind, const std::string& message) {
    if (check(kind)) {
        return advance();
    }
    throw ParseError(peek().loc, message + " (got " + tokenKindName(peek().kind) + ")");
}

bool Parser::isBuiltinTypeStart(size_t offset) const {
    TokenKind k = peek(offset).kind;
    return k == TokenKind::KwInt || k == TokenKind::KwFloat ||
           k == TokenKind::KwBool || k == TokenKind::KwString ||
           k == TokenKind::KwVoid || k == TokenKind::KwList ||
           k == TokenKind::KwAny;
}

bool Parser::looksLikeTypeAndVarDecl() const {
    if (isBuiltinTypeStart(0)) {
        if (peek(0).kind == TokenKind::KwList && peek(1).kind == TokenKind::Less) {
            return true;
        }
        return peek(1).kind == TokenKind::Ident;
    }
    // User class type declaration: `ClassName varName`
    if (peek(0).kind == TokenKind::Ident && peek(1).kind == TokenKind::Ident) {
        return true;
    }
    return false;
}

bool Parser::looksLikeFuncDecl() const {
    size_t i = 0;
    if (isBuiltinTypeStart(i)) {
        if (peek(i).kind == TokenKind::KwList && peek(i + 1).kind == TokenKind::Less) {
            i += 2;
            int depth = 1;
            while (depth > 0 && peek(i).kind != TokenKind::Eof) {
                if (peek(i).kind == TokenKind::Less) {
                    ++depth;
                } else if (peek(i).kind == TokenKind::Greater) {
                    --depth;
                }
                ++i;
            }
            if (depth != 0) {
                return false;
            }
        } else {
            ++i;
        }
    } else if (peek(i).kind == TokenKind::Ident) {
        ++i;
    } else {
        return false;
    }

    return peek(i).kind == TokenKind::Ident && peek(i + 1).kind == TokenKind::LParen;
}

TypeRef Parser::parseType() {
    SourceLoc loc = peek().loc;
    if (match(TokenKind::KwInt)) return TypeRef::makeInt();
    if (match(TokenKind::KwFloat)) return TypeRef::makeFloat();
    if (match(TokenKind::KwBool)) return TypeRef::makeBool();
    if (match(TokenKind::KwString)) return TypeRef::makeString();
    if (match(TokenKind::KwVoid)) return TypeRef::makeVoid();
    if (match(TokenKind::KwAny)) return TypeRef::makeAny();
    if (match(TokenKind::KwList)) {
        if (match(TokenKind::Less)) {
            TypeRef elem = parseType();
            expect(TokenKind::Greater, "expected '>' after list element type");
            return TypeRef::makeList(std::move(elem));
        }
        // Hybrid untyped list -> list<any>
        return TypeRef::makeList(TypeRef::makeAny());
    }
    if (match(TokenKind::Ident)) {
        return TypeRef::makeClass(previous().lexeme);
    }
    throw ParseError(loc, "expected type name");
}

Program Parser::parseProgram() {
    Program prog;
    while (!isAtEnd()) {
        prog.stmts.push_back(parseTopLevelStmt());
    }
    return prog;
}

StmtPtr Parser::parseTopLevelStmt() {
    if (check(TokenKind::KwLib)) {
        return parseLibImport();
    }
    if (check(TokenKind::KwClass)) {
        return parseClassDecl();
    }
    if (looksLikeFuncDecl()) {
        SourceLoc loc = peek().loc;
        TypeRef ret = parseType();
        Token name_tok = expect(TokenKind::Ident, "expected function name");
        return parseFuncDecl(std::move(ret), name_tok.lexeme, loc);
    }
    return parseStmt();
}

StmtPtr Parser::parseLibImport() {
    SourceLoc loc = expect(TokenKind::KwLib, "expected 'lib'").loc;
    auto stmt = std::make_unique<LibImportStmt>();
    stmt->loc = loc;
    if (match(TokenKind::StringLit)) {
        stmt->is_user_lib = true;
        stmt->name = previous().lexeme;
    } else if (match(TokenKind::Ident) || match(TokenKind::KwList)) {
        stmt->is_user_lib = false;
        stmt->name = previous().lexeme;
    } else {
        throw ParseError(peek().loc, "expected library name or string path after 'lib'");
    }
    expect(TokenKind::Semicolon, "expected ';' after lib import");
    return stmt;
}

StmtPtr Parser::parseClassDecl() {
    SourceLoc loc = expect(TokenKind::KwClass, "expected 'class'").loc;
    Token name_tok = expect(TokenKind::Ident, "expected class name");
    expect(TokenKind::LBrace, "expected '{' to start class body");

    auto cls = std::make_unique<ClassDeclStmt>();
    cls->loc = loc;
    cls->name = name_tok.lexeme;

    bool is_private = false; // public by default, like C++ struct

    while (!check(TokenKind::RBrace) && !isAtEnd()) {
        if (match(TokenKind::KwPrivate)) {
            expect(TokenKind::Colon, "expected ':' after 'private'");
            is_private = true;
            continue;
        }
        if (match(TokenKind::KwPublic)) {
            expect(TokenKind::Colon, "expected ':' after 'public'");
            is_private = false;
            continue;
        }

        // Constructor: ClassName(params) { ... }
        if (check(TokenKind::Ident) && peek().lexeme == cls->name && peek(1).kind == TokenKind::LParen) {
            Token ctor_tok = advance();
            ClassCtor ctor;
            ctor.is_private = is_private;
            ctor.name = ctor_tok.lexeme;
            ctor.loc = ctor_tok.loc;
            ctor.params = parseParamList();
            ctor.body = parseBlock();
            cls->ctors.push_back(std::move(ctor));
            continue;
        }

        // Method: RetType methodName(params) { ... }
        if (looksLikeFuncDecl()) {
            SourceLoc mloc = peek().loc;
            TypeRef ret = parseType();
            Token mname = expect(TokenKind::Ident, "expected method name");
            ClassMethod method;
            method.is_private = is_private;
            method.return_type = std::move(ret);
            method.name = mname.lexeme;
            method.loc = mloc;
            method.params = parseParamList();
            method.body = parseBlock();
            cls->methods.push_back(std::move(method));
            continue;
        }

        // Field declaration(s): Type a, b = expr;
        TypeRef ftype = parseType();
        do {
            Token fname = expect(TokenKind::Ident, "expected field name");
            ClassField field;
            field.is_private = is_private;
            field.type = ftype;
            field.name = fname.lexeme;
            field.loc = fname.loc;
            if (match(TokenKind::Equal)) {
                field.init_expr = parseExpr();
            }
            cls->fields.push_back(std::move(field));
        } while (match(TokenKind::Comma));
        expect(TokenKind::Semicolon, "expected ';' after field declaration");
    }

    expect(TokenKind::RBrace, "expected '}' to close class body");
    match(TokenKind::Semicolon); // optional trailing semicolon
    return cls;
}

std::vector<Param> Parser::parseParamList() {
    expect(TokenKind::LParen, "expected '('");
    std::vector<Param> params;
    if (!check(TokenKind::RParen)) {
        do {
            SourceLoc ploc = peek().loc;
            TypeRef ptype = parseType();
            Token pname = expect(TokenKind::Ident, "expected parameter name");
            params.push_back(Param{std::move(ptype), pname.lexeme, ploc});
        } while (match(TokenKind::Comma));
    }
    expect(TokenKind::RParen, "expected ')'");
    return params;
}

StmtPtr Parser::parseFuncDecl(TypeRef ret_type, const std::string& name, const SourceLoc& loc) {
    auto fn = std::make_unique<FuncDeclStmt>();
    fn->loc = loc;
    fn->return_type = std::move(ret_type);
    fn->name = name;
    fn->params = parseParamList();
    fn->body = parseBlock();
    return fn;
}

StmtPtr Parser::parseStmt() {
    if (check(TokenKind::KwEcho)) return parseEchoStmt();
    if (check(TokenKind::KwInput)) return parseInputStmt();
    if (check(TokenKind::KwClear)) return parseClearStmt();
    if (check(TokenKind::KwCls)) return parseClsStmt();
    if (check(TokenKind::KwEnd)) return parseEndStmt();
    if (check(TokenKind::KwReturn)) return parseReturnStmt();
    if (check(TokenKind::KwIf)) return parseIfStmt();
    if (check(TokenKind::KwWhile)) return parseWhileStmt();
    if (check(TokenKind::KwFor)) return parseForStmt();
    if (match(TokenKind::KwBreak)) {
        SourceLoc loc = previous().loc;
        expect(TokenKind::Semicolon, "expected ';' after 'break'");
        auto s = std::make_unique<BreakStmt>();
        s->loc = loc;
        return s;
    }
    if (match(TokenKind::KwContinue)) {
        SourceLoc loc = previous().loc;
        expect(TokenKind::Semicolon, "expected ';' after 'continue'");
        auto s = std::make_unique<ContinueStmt>();
        s->loc = loc;
        return s;
    }
    if (check(TokenKind::LBrace)) return parseBlock();

    if (looksLikeTypeAndVarDecl()) {
        SourceLoc loc = peek().loc;
        TypeRef type = parseType();
        return parseVarDecl(std::move(type), loc, true);
    }

    SourceLoc loc = peek().loc;
    auto expr = parseExpr();
    expect(TokenKind::Semicolon, "expected ';' after expression");
    auto stmt = std::make_unique<ExprStmt>();
    stmt->loc = loc;
    stmt->expr = std::move(expr);
    return stmt;
}

StmtPtr Parser::parseVarDecl(TypeRef type, const SourceLoc& loc, bool consume_semicolon) {
    auto stmt = std::make_unique<VarDeclStmt>();
    stmt->loc = loc;
    stmt->type = std::move(type);

    do {
        Token name_tok = expect(TokenKind::Ident, "expected variable name");
        VarDeclarator d;
        d.name = name_tok.lexeme;
        d.loc = name_tok.loc;
        if (match(TokenKind::LBracket)) {
            d.has_ctor_args = true;
            if (!check(TokenKind::RBracket)) {
                d.ctor_args = parseArgList(TokenKind::RBracket);
            }
            expect(TokenKind::RBracket, "expected ']' after constructor arguments");
        } else if (match(TokenKind::Equal)) {
            d.init_expr = parseExpr();
        }
        stmt->decls.push_back(std::move(d));
    } while (match(TokenKind::Comma));

    if (consume_semicolon) {
        expect(TokenKind::Semicolon, "expected ';' after variable declaration");
    }
    return stmt;
}

StmtPtr Parser::parseEchoStmt() {
    SourceLoc loc = expect(TokenKind::KwEcho, "expected 'echo'").loc;
    auto stmt = std::make_unique<EchoStmt>();
    stmt->loc = loc;

    // Parse `-n` as no-newline flag only when followed by another expression token before `;`.
    if (peek(0).kind == TokenKind::Minus &&
        peek(1).kind == TokenKind::Ident &&
        peek(1).lexeme == "n" &&
        peek(2).kind != TokenKind::Semicolon &&
        peek(2).kind != TokenKind::Eof) {
        advance(); // '-'
        advance(); // 'n'
        stmt->no_newline = true;
    }

    stmt->expr = parseExpr();
    expect(TokenKind::Semicolon, "expected ';' after echo statement");
    return stmt;
}

StmtPtr Parser::parseInputStmt() {
    SourceLoc loc = expect(TokenKind::KwInput, "expected 'input'").loc;
    auto stmt = std::make_unique<InputStmt>();
    stmt->loc = loc;

    if (check(TokenKind::StringLit) || check(TokenKind::InterpPart)) {
        stmt->prompt = parseExpr();
        expect(TokenKind::Comma, "expected ',' between input prompt and variable");
    }

    do {
        SourceLoc tloc = peek().loc;
        ExprPtr target = parseExpr();
        if (!dynamic_cast<IdentExpr*>(target.get()) &&
            !dynamic_cast<MemberExpr*>(target.get()) &&
            !dynamic_cast<IndexExpr*>(target.get())) {
            throw ParseError(tloc, "invalid input target (expected variable, field, or list element)");
        }
        stmt->targets.push_back(std::move(target));
    } while (match(TokenKind::Comma));

    expect(TokenKind::Semicolon, "expected ';' after input statement");
    return stmt;
}

StmtPtr Parser::parseClearStmt() {
    SourceLoc loc = expect(TokenKind::KwClear, "expected 'clear'").loc;
    auto stmt = std::make_unique<ClearStmt>();
    stmt->loc = loc;

    if (check(TokenKind::Ident) && peek().lexeme == "all" && peek(1).kind == TokenKind::Semicolon) {
        advance(); // 'all'
        stmt->clear_all = true;
        expect(TokenKind::Semicolon, "expected ';' after 'clear all'");
        return stmt;
    }

    do {
        Token target = expect(TokenKind::Ident, "expected variable name after 'clear'");
        stmt->targets.push_back(target.lexeme);
    } while (match(TokenKind::Comma));

    expect(TokenKind::Semicolon, "expected ';' after clear statement");
    return stmt;
}

StmtPtr Parser::parseClsStmt() {
    SourceLoc loc = expect(TokenKind::KwCls, "expected 'cls'").loc;
    if (match(TokenKind::LParen)) {
        expect(TokenKind::RParen, "expected ')' after 'cls('");
    }
    expect(TokenKind::Semicolon, "expected ';' after 'cls'");
    auto stmt = std::make_unique<ClsStmt>();
    stmt->loc = loc;
    return stmt;
}

StmtPtr Parser::parseEndStmt() {
    SourceLoc loc = expect(TokenKind::KwEnd, "expected 'end'").loc;
    auto stmt = std::make_unique<EndStmt>();
    stmt->loc = loc;
    if (match(TokenKind::LParen)) {
        if (!check(TokenKind::RParen)) {
            stmt->code = parseExpr();
        }
        expect(TokenKind::RParen, "expected ')' after end argument");
    }
    expect(TokenKind::Semicolon, "expected ';' after 'end'");
    return stmt;
}

StmtPtr Parser::parseReturnStmt() {
    SourceLoc loc = expect(TokenKind::KwReturn, "expected 'return'").loc;
    auto stmt = std::make_unique<ReturnStmt>();
    stmt->loc = loc;
    if (!check(TokenKind::Semicolon)) {
        stmt->value = parseExpr();
    }
    expect(TokenKind::Semicolon, "expected ';' after return statement");
    return stmt;
}

StmtPtr Parser::parseIfStmt() {
    SourceLoc loc = expect(TokenKind::KwIf, "expected 'if'").loc;
    // Parentheses are optional: both `if (cond) {` and `if cond {` work cleanly.
    ExprPtr cond = parseExpr();
    auto then_branch = parseBlock();
    StmtPtr else_branch;
    if (match(TokenKind::KwElse)) {
        if (check(TokenKind::KwIf)) {
            else_branch = parseIfStmt();
        } else {
            else_branch = parseBlock();
        }
    }
    auto stmt = std::make_unique<IfStmt>();
    stmt->loc = loc;
    stmt->cond = std::move(cond);
    stmt->then_branch = std::move(then_branch);
    stmt->else_branch = std::move(else_branch);
    return stmt;
}

StmtPtr Parser::parseWhileStmt() {
    SourceLoc loc = expect(TokenKind::KwWhile, "expected 'while'").loc;
    // Parentheses are optional: both `while (cond) {` and `while cond {` work cleanly.
    ExprPtr cond = parseExpr();
    auto body = parseBlock();
    auto stmt = std::make_unique<WhileStmt>();
    stmt->loc = loc;
    stmt->cond = std::move(cond);
    stmt->body = std::move(body);
    return stmt;
}

StmtPtr Parser::parseForStmt() {
    SourceLoc loc = expect(TokenKind::KwFor, "expected 'for'").loc;
    bool has_paren = match(TokenKind::LParen);

    // Detect range-based `for Type var : iterable { ... }`
    if (looksLikeTypeAndVarDecl()) {
        size_t saved_pos = pos_;
        TypeRef etype = parseType();
        if (check(TokenKind::Ident) && peek(1).kind == TokenKind::Colon) {
            Token vtok = advance(); // var name
            advance();              // ':'
            ExprPtr iter = parseExpr();
            if (has_paren) {
                expect(TokenKind::RParen, "expected ')' after range-for header");
            }
            auto body = parseBlock();
            auto fe = std::make_unique<ForEachStmt>();
            fe->loc = loc;
            fe->elem_type = std::move(etype);
            fe->var_name = vtok.lexeme;
            fe->var_loc = vtok.loc;
            fe->iterable = std::move(iter);
            fe->body = std::move(body);
            return fe;
        }
        pos_ = saved_pos;
    }

    StmtPtr init;
    if (match(TokenKind::Semicolon)) {
        // no init
    } else if (looksLikeTypeAndVarDecl()) {
        SourceLoc iloc = peek().loc;
        TypeRef type = parseType();
        init = parseVarDecl(std::move(type), iloc, true);
    } else {
        SourceLoc iloc = peek().loc;
        ExprPtr e = parseExpr();
        expect(TokenKind::Semicolon, "expected ';' after for initializer");
        auto es = std::make_unique<ExprStmt>();
        es->loc = iloc;
        es->expr = std::move(e);
        init = std::move(es);
    }

    ExprPtr cond;
    if (!check(TokenKind::Semicolon)) {
        cond = parseExpr();
    }
    expect(TokenKind::Semicolon, "expected ';' after for condition");

    ExprPtr step;
    TokenKind stop_tok = has_paren ? TokenKind::RParen : TokenKind::LBrace;
    if (!check(stop_tok)) {
        step = parseExpr();
    }
    if (has_paren) {
        expect(TokenKind::RParen, "expected ')' after for step");
    }

    auto body = parseBlock();
    auto stmt = std::make_unique<ForStmt>();
    stmt->loc = loc;
    stmt->init = std::move(init);
    stmt->cond = std::move(cond);
    stmt->step = std::move(step);
    stmt->body = std::move(body);
    return stmt;
}

std::unique_ptr<BlockStmt> Parser::parseBlock() {
    SourceLoc loc = expect(TokenKind::LBrace, "expected '{'").loc;
    auto block = std::make_unique<BlockStmt>();
    block->loc = loc;
    while (!check(TokenKind::RBrace) && !isAtEnd()) {
        block->stmts.push_back(parseStmt());
    }
    expect(TokenKind::RBrace, "expected '}'");
    return block;
}

ExprPtr Parser::parseExpr(bool allow_pipe) {
    ExprPtr expr = parseAssign();
    if (allow_pipe && match(TokenKind::Pipe)) {
        SourceLoc ploc = previous().loc;
        ExprPtr true_expr = parseAssign();
        expect(TokenKind::Comma, "expected ',' between true and false branches in conditional interpolation");
        ExprPtr false_expr = parseAssign();
        auto pipe = std::make_unique<CondPipeExpr>();
        pipe->loc = ploc;
        pipe->cond = std::move(expr);
        pipe->true_expr = std::move(true_expr);
        pipe->false_expr = std::move(false_expr);
        return pipe;
    }
    return expr;
}

ExprPtr Parser::parseAssign() {
    ExprPtr expr = parseOr();
    if (match(TokenKind::Equal) || match(TokenKind::PlusEqual) ||
        match(TokenKind::MinusEqual) || match(TokenKind::StarEqual) ||
        match(TokenKind::SlashEqual) || match(TokenKind::PercentEqual)) {
        Token op_tok = previous();
        ExprPtr value = parseAssign();
        auto* as_ident = dynamic_cast<IdentExpr*>(expr.get());
        auto* as_member = dynamic_cast<MemberExpr*>(expr.get());
        auto* as_index = dynamic_cast<IndexExpr*>(expr.get());
        if (!as_ident && !as_member && !as_index) {
            throw ParseError(op_tok.loc, "invalid assignment target");
        }
        auto assign = std::make_unique<AssignExpr>();
        assign->loc = op_tok.loc;
        assign->op = op_tok.lexeme;
        assign->target = std::move(expr);
        assign->value = std::move(value);
        return assign;
    }
    return expr;
}

ExprPtr Parser::parseOr() {
    ExprPtr expr = parseAnd();
    while (match(TokenKind::OrOr)) {
        Token op = previous();
        auto bin = std::make_unique<BinaryExpr>();
        bin->loc = op.loc;
        bin->op = op.lexeme;
        bin->left = std::move(expr);
        bin->right = parseAnd();
        expr = std::move(bin);
    }
    return expr;
}

ExprPtr Parser::parseAnd() {
    ExprPtr expr = parseEquality();
    while (match(TokenKind::AndAnd)) {
        Token op = previous();
        auto bin = std::make_unique<BinaryExpr>();
        bin->loc = op.loc;
        bin->op = op.lexeme;
        bin->left = std::move(expr);
        bin->right = parseEquality();
        expr = std::move(bin);
    }
    return expr;
}

ExprPtr Parser::parseEquality() {
    ExprPtr expr = parseComparison();
    while (match(TokenKind::EqualEqual) || match(TokenKind::BangEqual)) {
        Token op = previous();
        auto bin = std::make_unique<BinaryExpr>();
        bin->loc = op.loc;
        bin->op = op.lexeme;
        bin->left = std::move(expr);
        bin->right = parseComparison();
        expr = std::move(bin);
    }
    return expr;
}

ExprPtr Parser::parseComparison() {
    ExprPtr expr = parseTerm();
    while (match(TokenKind::Less) || match(TokenKind::LessEqual) ||
           match(TokenKind::Greater) || match(TokenKind::GreaterEqual)) {
        Token op = previous();
        auto bin = std::make_unique<BinaryExpr>();
        bin->loc = op.loc;
        bin->op = op.lexeme;
        bin->left = std::move(expr);
        bin->right = parseTerm();
        expr = std::move(bin);
    }
    return expr;
}

ExprPtr Parser::parseTerm() {
    ExprPtr expr = parseFactor();
    while (match(TokenKind::Plus) || match(TokenKind::Minus)) {
        Token op = previous();
        auto bin = std::make_unique<BinaryExpr>();
        bin->loc = op.loc;
        bin->op = op.lexeme;
        bin->left = std::move(expr);
        bin->right = parseFactor();
        expr = std::move(bin);
    }
    return expr;
}

ExprPtr Parser::parseFactor() {
    ExprPtr expr = parseUnary();
    while (match(TokenKind::Star) || match(TokenKind::Slash) || match(TokenKind::Percent)) {
        Token op = previous();
        auto bin = std::make_unique<BinaryExpr>();
        bin->loc = op.loc;
        bin->op = op.lexeme;
        bin->left = std::move(expr);
        bin->right = parseUnary();
        expr = std::move(bin);
    }
    return expr;
}

ExprPtr Parser::parseUnary() {
    if (match(TokenKind::PlusPlus) || match(TokenKind::MinusMinus)) {
        Token op = previous();
        ExprPtr target = parseUnary();
        if (!dynamic_cast<IdentExpr*>(target.get()) &&
            !dynamic_cast<MemberExpr*>(target.get()) &&
            !dynamic_cast<IndexExpr*>(target.get())) {
            throw ParseError(op.loc, "invalid operand for '" + op.lexeme + "'");
        }
        auto up = std::make_unique<UpdateExpr>();
        up->loc = op.loc;
        up->op = op.lexeme;
        up->is_prefix = true;
        up->target = std::move(target);
        return up;
    }
    if (match(TokenKind::Minus) || match(TokenKind::Bang)) {
        Token op = previous();
        auto un = std::make_unique<UnaryExpr>();
        un->loc = op.loc;
        un->op = op.lexeme;
        un->operand = parseUnary();
        return un;
    }
    return parsePostfix();
}

ExprPtr Parser::parsePostfix() {
    ExprPtr expr = parsePrimary();
    while (true) {
        if (match(TokenKind::Dot)) {
            Token member;
            if (match(TokenKind::Ident) || match(TokenKind::KwClear)) {
                member = previous();
            } else {
                throw ParseError(peek().loc, std::string("expected member name after '.' (got ") + tokenKindName(peek().kind) + ")");
            }
            if (match(TokenKind::LParen)) {
                auto call = std::make_unique<MethodCallExpr>();
                call->loc = member.loc;
                call->object = std::move(expr);
                call->method = member.lexeme;
                if (!check(TokenKind::RParen)) {
                    call->args = parseArgList(TokenKind::RParen);
                }
                expect(TokenKind::RParen, "expected ')' after method arguments");
                expr = std::move(call);
            } else {
                auto mem = std::make_unique<MemberExpr>();
                mem->loc = member.loc;
                mem->object = std::move(expr);
                mem->member = member.lexeme;
                expr = std::move(mem);
            }
        } else if (match(TokenKind::LBracket)) {
            SourceLoc bloc = previous().loc;
            ExprPtr idx = parseExpr();
            expect(TokenKind::RBracket, "expected ']' after index expression");
            auto node = std::make_unique<IndexExpr>();
            node->loc = bloc;
            node->object = std::move(expr);
            node->index = std::move(idx);
            expr = std::move(node);
        } else if (match(TokenKind::PlusPlus) || match(TokenKind::MinusMinus)) {
            Token op = previous();
            if (!dynamic_cast<IdentExpr*>(expr.get()) &&
                !dynamic_cast<MemberExpr*>(expr.get()) &&
                !dynamic_cast<IndexExpr*>(expr.get())) {
                throw ParseError(op.loc, "invalid operand for '" + op.lexeme + "'");
            }
            auto up = std::make_unique<UpdateExpr>();
            up->loc = op.loc;
            up->op = op.lexeme;
            up->is_prefix = false;
            up->target = std::move(expr);
            expr = std::move(up);
        } else {
            break;
        }
    }
    return expr;
}

std::vector<ExprPtr> Parser::parseArgList(TokenKind end_token) {
    std::vector<ExprPtr> args;
    if (!check(end_token)) {
        do {
            args.push_back(parseExpr());
        } while (match(TokenKind::Comma));
    }
    return args;
}

ExprPtr Parser::parseInterpString() {
    auto node = std::make_unique<InterpStringExpr>();
    node->loc = peek().loc;

    while (true) {
        if (match(TokenKind::InterpPart)) {
            if (!previous().lexeme.empty()) {
                InterpPart lit;
                lit.is_expr = false;
                lit.literal = previous().lexeme;
                node->parts.push_back(std::move(lit));
            }
            ExprPtr sub = parseExpr(true);
            // The lexer already consumes the closing '}' when resuming the string literal
            // and emits the next InterpPart or InterpEnd token directly.
            InterpPart expr_part;
            expr_part.is_expr = true;
            expr_part.expr = std::move(sub);
            node->parts.push_back(std::move(expr_part));
        } else if (match(TokenKind::InterpEnd)) {
            if (!previous().lexeme.empty()) {
                InterpPart lit;
                lit.is_expr = false;
                lit.literal = previous().lexeme;
                node->parts.push_back(std::move(lit));
            }
            break;
        } else {
            throw ParseError(peek().loc, "expected continuation of interpolated string");
        }
    }
    return node;
}

ExprPtr Parser::parsePrimary() {
    if (match(TokenKind::IntLit)) {
        auto lit = std::make_unique<IntLitExpr>();
        lit->loc = previous().loc;
        lit->value = std::stoi(previous().lexeme);
        return lit;
    }
    if (match(TokenKind::FloatLit)) {
        auto lit = std::make_unique<FloatLitExpr>();
        lit->loc = previous().loc;
        lit->value = std::stod(previous().lexeme);
        return lit;
    }
    if (match(TokenKind::KwTrue)) {
        auto lit = std::make_unique<BoolLitExpr>();
        lit->loc = previous().loc;
        lit->value = true;
        return lit;
    }
    if (match(TokenKind::KwFalse)) {
        auto lit = std::make_unique<BoolLitExpr>();
        lit->loc = previous().loc;
        lit->value = false;
        return lit;
    }
    if (match(TokenKind::StringLit)) {
        auto lit = std::make_unique<StringLitExpr>();
        lit->loc = previous().loc;
        lit->value = previous().lexeme;
        return lit;
    }
    if (check(TokenKind::InterpPart)) {
        return parseInterpString();
    }
    if (match(TokenKind::LBracket)) {
        SourceLoc lloc = previous().loc;
        auto list_lit = std::make_unique<ListLitExpr>();
        list_lit->loc = lloc;
        if (!check(TokenKind::RBracket)) {
            list_lit->elements = parseArgList(TokenKind::RBracket);
        }
        expect(TokenKind::RBracket, "expected ']' to close list literal");
        return list_lit;
    }
    if (isBuiltinTypeStart(0)) {
        SourceLoc tloc = peek().loc;
        TypeRef t;
        if (match(TokenKind::KwInt)) t = TypeRef::makeInt();
        else if (match(TokenKind::KwFloat)) t = TypeRef::makeFloat();
        else if (match(TokenKind::KwBool)) t = TypeRef::makeBool();
        else if (match(TokenKind::KwString)) t = TypeRef::makeString();
        else if (match(TokenKind::KwVoid)) t = TypeRef::makeVoid();
        else if (match(TokenKind::KwAny)) t = TypeRef::makeAny();
        else if (match(TokenKind::KwList)) t = TypeRef::makeList(TypeRef::makeAny());
        auto tl = std::make_unique<TypeLitExpr>();
        tl->loc = tloc;
        tl->type = std::move(t);
        return tl;
    }
    if (match(TokenKind::LParen)) {
        ExprPtr inner = parseExpr();
        expect(TokenKind::RParen, "expected ')'");
        return inner;
    }
    if (match(TokenKind::Ident)) {
        Token id = previous();
        if (match(TokenKind::LParen)) {
            auto call = std::make_unique<CallExpr>();
            call->loc = id.loc;
            call->callee_name = id.lexeme;
            if (!check(TokenKind::RParen)) {
                call->args = parseArgList(TokenKind::RParen);
            }
            expect(TokenKind::RParen, "expected ')' after function arguments");
            return call;
        }
        auto ident = std::make_unique<IdentExpr>();
        ident->loc = id.loc;
        ident->name = id.lexeme;
        return ident;
    }
    // Support cls() / end() as expressions? Handled as statements.
    throw ParseError(peek().loc, std::string("unexpected token ") + tokenKindName(peek().kind));
}

Program parseSource(const std::string& source, const std::string& filename) {
    Lexer lexer(source, filename);
    auto tokens = lexer.tokenize();
    Parser parser(std::move(tokens));
    return parser.parseProgram();
}

bool isCoreCppStdlib(const std::string& name) {
    return name == "basic" || name == "cleaning" || name == "math" ||
           name == "text" || name == "list" || name == "file" ||
           name == "time" || name == "random";
}

std::string resolveStdlibDir(const std::string& exe_dir, const std::string& source_file) {
    namespace fs = std::filesystem;
    auto isValid = [](const fs::path& p) {
        std::error_code ec;
        return fs::exists(p / "catherine" / "runtime.hpp", ec);
    };

    if (const char* env = std::getenv("CATHERINE_STDLIB")) {
        if (*env && isValid(env)) {
            return fs::weakly_canonical(env).string();
        }
    }
    if (!exe_dir.empty()) {
        fs::path parent = fs::path(exe_dir) / ".." / "stdlib";
        if (isValid(parent)) {
            return fs::weakly_canonical(parent).string();
        }
        fs::path sibling = fs::path(exe_dir) / "stdlib";
        if (isValid(sibling)) {
            return fs::weakly_canonical(sibling).string();
        }
    }
    std::error_code ec;
    fs::path cwd = fs::current_path(ec) / "stdlib";
    if (!ec && isValid(cwd)) {
        return fs::weakly_canonical(cwd).string();
    }
    if (!source_file.empty()) {
        fs::path cur = fs::weakly_canonical(fs::path(source_file), ec);
        if (!ec) {
            cur = cur.parent_path();
            while (!cur.empty()) {
                fs::path cand = cur / "stdlib";
                if (isValid(cand)) {
                    return fs::weakly_canonical(cand).string();
                }
                fs::path next = cur.parent_path();
                if (next == cur) break;
                cur = next;
            }
        }
    }
    return "";
}

static void loadFileRecursive(
    const std::filesystem::path& path,
    const std::string& stdlib_dir,
    std::unordered_set<std::string>& visited,
    std::vector<StmtPtr>& out_stmts) {
    namespace fs = std::filesystem;
    std::error_code ec;
    fs::path canon = fs::canonical(path, ec);
    if (ec) {
        throw ParseError(SourceLoc{path.string(), 1, 1}, "cannot open file '" + path.string() + "'");
    }
    std::string key = canon.string();
    if (visited.count(key)) {
        return;
    }
    visited.insert(key);

    std::ifstream ifs(canon);
    if (!ifs.is_open()) {
        throw ParseError(SourceLoc{key, 1, 1}, "cannot read file '" + key + "'");
    }
    std::ostringstream oss;
    oss << ifs.rdbuf();

    Program prog = parseSource(oss.str(), path.string());
    fs::path dir = canon.parent_path();

    for (auto& stmt : prog.stmts) {
        if (auto* lib = dynamic_cast<LibImportStmt*>(stmt.get())) {
            if (lib->is_user_lib) {
                fs::path target = dir / lib->name;
                if (target.extension().empty()) {
                    target += ".rine";
                }
                if (!fs::exists(target)) {
                    throw ParseError(lib->loc, "cannot find user library '" + lib->name + "' at '" + target.string() + "'");
                }
                loadFileRecursive(target, stdlib_dir, visited, out_stmts);
                continue;
            }
            if (!isCoreCppStdlib(lib->name) && !stdlib_dir.empty()) {
                fs::path target = fs::path(stdlib_dir) / lib->name / (lib->name + ".rine");
                if (fs::exists(target)) {
                    loadFileRecursive(target, stdlib_dir, visited, out_stmts);
                    continue;
                }
            }
        }
        out_stmts.push_back(std::move(stmt));
    }
}

Program expandStdlibImports(Program prog, const std::string& exe_dir) {
    namespace fs = std::filesystem;
    std::string stdlib_dir = resolveStdlibDir(exe_dir, "");
    if (stdlib_dir.empty()) {
        return prog;
    }
    std::unordered_set<std::string> visited;
    Program result;
    for (auto& stmt : prog.stmts) {
        if (auto* lib = dynamic_cast<LibImportStmt*>(stmt.get()); lib && !lib->is_user_lib && !isCoreCppStdlib(lib->name)) {
            fs::path target = fs::path(stdlib_dir) / lib->name / (lib->name + ".rine");
            if (fs::exists(target)) {
                loadFileRecursive(target, stdlib_dir, visited, result.stmts);
                continue;
            }
        }
        result.stmts.push_back(std::move(stmt));
    }
    return result;
}

Program loadProgramWithImports(const std::string& filepath, const std::string& exe_dir) {
    std::string stdlib_dir = resolveStdlibDir(exe_dir, filepath);
    std::unordered_set<std::string> visited;
    Program result;
    loadFileRecursive(std::filesystem::path(filepath), stdlib_dir, visited, result.stmts);
    return result;
}

} // namespace cath
