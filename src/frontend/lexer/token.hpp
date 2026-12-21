#pragma once

#include <string>

namespace cath {

struct SourceLoc {
    std::string file = "<input>";
    int line = 1;
    int col = 1;

    std::string format() const {
        return file + ":" + std::to_string(line) + ":" + std::to_string(col);
    }
};

enum class TokenKind {
    // End of file
    Eof,

    // Identifiers and literals
    Ident,
    IntLit,
    FloatLit,
    StringLit,
    InterpPart, // Text before `${` inside an interpolated string
    InterpEnd,  // Text after closing `}` up to closing `"`

    // Keywords
    KwLib,
    KwClass,
    KwPrivate,
    KwPublic,
    KwInt,
    KwFloat,
    KwBool,
    KwString,
    KwVoid,
    KwList,
    KwAny,
    KwTrue,
    KwFalse,
    KwEcho,
    KwInput,
    KwClear,
    KwCls,
    KwEnd,
    KwIf,
    KwElse,
    KwWhile,
    KwFor,
    KwBreak,
    KwContinue,
    KwReturn,

    // Punctuation
    LParen,
    RParen,
    LBrace,
    RBrace,
    LBracket,
    RBracket,
    Semicolon,
    Comma,
    Dot,
    Colon,
    Pipe,

    // Operators
    Plus,
    PlusPlus,
    Minus,
    MinusMinus,
    Star,
    Slash,
    Percent,
    Equal,
    PlusEqual,
    MinusEqual,
    StarEqual,
    SlashEqual,
    PercentEqual,
    EqualEqual,
    BangEqual,
    Less,
    LessEqual,
    Greater,
    GreaterEqual,
    AndAnd,
    OrOr,
    Bang,
};

struct Token {
    TokenKind kind = TokenKind::Eof;
    std::string lexeme;
    SourceLoc loc;
};

const char* tokenKindName(TokenKind kind);

} // namespace cath
