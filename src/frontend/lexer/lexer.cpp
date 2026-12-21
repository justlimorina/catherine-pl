#include "frontend/lexer/lexer.hpp"
#include <cctype>
#include <unordered_map>

namespace cath {

const char* tokenKindName(TokenKind kind) {
    switch (kind) {
        case TokenKind::Eof: return "end of file";
        case TokenKind::Ident: return "identifier";
        case TokenKind::IntLit: return "integer literal";
        case TokenKind::FloatLit: return "float literal";
        case TokenKind::StringLit: return "string literal";
        case TokenKind::InterpPart: return "interpolated string part";
        case TokenKind::InterpEnd: return "interpolated string end";
        case TokenKind::KwLib: return "'lib'";
        case TokenKind::KwClass: return "'class'";
        case TokenKind::KwPrivate: return "'private'";
        case TokenKind::KwPublic: return "'public'";
        case TokenKind::KwInt: return "'int'";
        case TokenKind::KwFloat: return "'float'";
        case TokenKind::KwBool: return "'bool'";
        case TokenKind::KwString: return "'string'";
        case TokenKind::KwVoid: return "'void'";
        case TokenKind::KwList: return "'list'";
        case TokenKind::KwAny: return "'any'";
        case TokenKind::KwTrue: return "'true'";
        case TokenKind::KwFalse: return "'false'";
        case TokenKind::KwEcho: return "'echo'";
        case TokenKind::KwInput: return "'input'";
        case TokenKind::KwClear: return "'clear'";
        case TokenKind::KwCls: return "'cls'";
        case TokenKind::KwEnd: return "'end'";
        case TokenKind::KwIf: return "'if'";
        case TokenKind::KwElse: return "'else'";
        case TokenKind::KwWhile: return "'while'";
        case TokenKind::KwFor: return "'for'";
        case TokenKind::KwBreak: return "'break'";
        case TokenKind::KwContinue: return "'continue'";
        case TokenKind::KwReturn: return "'return'";
        case TokenKind::LParen: return "'('";
        case TokenKind::RParen: return "')'";
        case TokenKind::LBrace: return "'{'";
        case TokenKind::RBrace: return "'}'";
        case TokenKind::LBracket: return "'['";
        case TokenKind::RBracket: return "']'";
        case TokenKind::Semicolon: return "';'";
        case TokenKind::Comma: return "','";
        case TokenKind::Dot: return "'.'";
        case TokenKind::Colon: return "':'";
        case TokenKind::Pipe: return "'|'";
        case TokenKind::Plus: return "'+'";
        case TokenKind::PlusPlus: return "'++'";
        case TokenKind::Minus: return "'-'";
        case TokenKind::MinusMinus: return "'--'";
        case TokenKind::Star: return "'*'";
        case TokenKind::Slash: return "'/'";
        case TokenKind::Percent: return "'%'";
        case TokenKind::Equal: return "'='";
        case TokenKind::PlusEqual: return "'+='";
        case TokenKind::MinusEqual: return "'-='";
        case TokenKind::StarEqual: return "'*='";
        case TokenKind::SlashEqual: return "'/='";
        case TokenKind::PercentEqual: return "'%='";
        case TokenKind::EqualEqual: return "'=='";
        case TokenKind::BangEqual: return "'!='";
        case TokenKind::Less: return "'<'";
        case TokenKind::LessEqual: return "'<='";
        case TokenKind::Greater: return "'>'";
        case TokenKind::GreaterEqual: return "'>='";
        case TokenKind::AndAnd: return "'&&'";
        case TokenKind::OrOr: return "'||'";
        case TokenKind::Bang: return "'!'";
    }
    return "unknown token";
}

Lexer::Lexer(std::string source, std::string filename)
    : source_(std::move(source)), filename_(std::move(filename)) {}

char Lexer::peek(size_t offset) const {
    if (pos_ + offset >= source_.size()) {
        return '\0';
    }
    return source_[pos_ + offset];
}

char Lexer::advance() {
    char c = source_[pos_++];
    if (c == '\n') {
        ++line_;
        col_ = 1;
    } else {
        ++col_;
    }
    return c;
}

bool Lexer::isAtEnd() const {
    return pos_ >= source_.size();
}

SourceLoc Lexer::currentLoc() const {
    return SourceLoc{filename_, line_, col_};
}

void Lexer::skipWhitespaceAndComments() {
    while (!isAtEnd()) {
        char c = peek();
        if (std::isspace(static_cast<unsigned char>(c))) {
            advance();
            continue;
        }
        if (c == '/' && peek(1) == '/') {
            while (!isAtEnd() && peek() != '\n') {
                advance();
            }
            continue;
        }
        if (c == '/' && peek(1) == '*') {
            SourceLoc start = currentLoc();
            advance();
            advance();
            bool closed = false;
            while (!isAtEnd()) {
                if (peek() == '*' && peek(1) == '/') {
                    advance();
                    advance();
                    closed = true;
                    break;
                }
                advance();
            }
            if (!closed) {
                throw LexError(start, "unterminated block comment");
            }
            continue;
        }
        break;
    }
}

Token Lexer::lexString(bool continuation) {
    SourceLoc start = currentLoc();
    if (!continuation) {
        advance(); // opening '"'
    }
    std::string value;
    while (!isAtEnd()) {
        char c = peek();
        if (c == '"') {
            advance(); // closing '"'
            return Token{continuation ? TokenKind::InterpEnd : TokenKind::StringLit, value, start};
        }
        if (c == '$' && peek(1) == '{') {
            advance(); // '$'
            advance(); // '{'
            interp_brace_depths_.push_back(0);
            return Token{TokenKind::InterpPart, value, start};
        }
        if (c == '\\') {
            advance();
            if (isAtEnd()) {
                throw LexError(start, "unterminated escape sequence in string literal");
            }
            char esc = advance();
            switch (esc) {
                case 'n': value.push_back('\n'); break;
                case 't': value.push_back('\t'); break;
                case 'r': value.push_back('\r'); break;
                case '"': value.push_back('"'); break;
                case '\\': value.push_back('\\'); break;
                case '$': value.push_back('$'); break;
                default:
                    throw LexError(currentLoc(), std::string("unknown escape sequence '\\") + esc + "'");
            }
            continue;
        }
        if (c == '\n') {
            throw LexError(start, "unterminated string literal");
        }
        value.push_back(advance());
    }
    throw LexError(start, "unterminated string literal");
}

Token Lexer::lexNumber() {
    SourceLoc start = currentLoc();
    std::string text;
    while (!isAtEnd() && std::isdigit(static_cast<unsigned char>(peek()))) {
        text.push_back(advance());
    }
    bool is_float = false;
    if (peek() == '.' && std::isdigit(static_cast<unsigned char>(peek(1)))) {
        is_float = true;
        text.push_back(advance()); // '.'
        while (!isAtEnd() && std::isdigit(static_cast<unsigned char>(peek()))) {
            text.push_back(advance());
        }
    }
    return Token{is_float ? TokenKind::FloatLit : TokenKind::IntLit, text, start};
}

Token Lexer::lexIdentOrKeyword() {
    static const std::unordered_map<std::string, TokenKind> kKeywords = {
        {"lib", TokenKind::KwLib},
        {"class", TokenKind::KwClass},
        {"private", TokenKind::KwPrivate},
        {"public", TokenKind::KwPublic},
        {"int", TokenKind::KwInt},
        {"float", TokenKind::KwFloat},
        {"bool", TokenKind::KwBool},
        {"string", TokenKind::KwString},
        {"void", TokenKind::KwVoid},
        {"list", TokenKind::KwList},
        {"any", TokenKind::KwAny},
        {"true", TokenKind::KwTrue},
        {"false", TokenKind::KwFalse},
        {"echo", TokenKind::KwEcho},
        {"input", TokenKind::KwInput},
        {"clear", TokenKind::KwClear},
        {"cls", TokenKind::KwCls},
        {"end", TokenKind::KwEnd},
        {"if", TokenKind::KwIf},
        {"else", TokenKind::KwElse},
        {"while", TokenKind::KwWhile},
        {"for", TokenKind::KwFor},
        {"break", TokenKind::KwBreak},
        {"continue", TokenKind::KwContinue},
        {"return", TokenKind::KwReturn},
    };

    SourceLoc start = currentLoc();
    std::string text;
    while (!isAtEnd() && (std::isalnum(static_cast<unsigned char>(peek())) || peek() == '_')) {
        text.push_back(advance());
    }
    auto it = kKeywords.find(text);
    if (it != kKeywords.end()) {
        return Token{it->second, text, start};
    }
    return Token{TokenKind::Ident, text, start};
}

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> tokens;
    while (true) {
        skipWhitespaceAndComments();
        if (isAtEnd()) {
            if (!interp_brace_depths_.empty()) {
                throw LexError(currentLoc(), "unterminated string interpolation");
            }
            tokens.push_back(Token{TokenKind::Eof, "", currentLoc()});
            break;
        }

        SourceLoc loc = currentLoc();
        char c = peek();

        if (c == '"') {
            tokens.push_back(lexString(false));
            continue;
        }
        if (std::isdigit(static_cast<unsigned char>(c))) {
            tokens.push_back(lexNumber());
            continue;
        }
        if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
            tokens.push_back(lexIdentOrKeyword());
            continue;
        }

        advance();
        switch (c) {
            case '(': tokens.push_back({TokenKind::LParen, "(", loc}); break;
            case ')': tokens.push_back({TokenKind::RParen, ")", loc}); break;
            case '{':
                if (!interp_brace_depths_.empty()) {
                    ++interp_brace_depths_.back();
                }
                tokens.push_back({TokenKind::LBrace, "{", loc});
                break;
            case '}':
                if (!interp_brace_depths_.empty()) {
                    if (interp_brace_depths_.back() == 0) {
                        interp_brace_depths_.pop_back();
                        tokens.push_back(lexString(true));
                        break;
                    }
                    --interp_brace_depths_.back();
                }
                tokens.push_back({TokenKind::RBrace, "}", loc});
                break;
            case '[': tokens.push_back({TokenKind::LBracket, "[", loc}); break;
            case ']': tokens.push_back({TokenKind::RBracket, "]", loc}); break;
            case ';': tokens.push_back({TokenKind::Semicolon, ";", loc}); break;
            case ',': tokens.push_back({TokenKind::Comma, ",", loc}); break;
            case '.': tokens.push_back({TokenKind::Dot, ".", loc}); break;
            case ':': tokens.push_back({TokenKind::Colon, ":", loc}); break;
            case '+':
                if (peek() == '+') {
                    advance();
                    tokens.push_back({TokenKind::PlusPlus, "++", loc});
                } else if (peek() == '=') {
                    advance();
                    tokens.push_back({TokenKind::PlusEqual, "+=", loc});
                } else {
                    tokens.push_back({TokenKind::Plus, "+", loc});
                }
                break;
            case '-':
                if (peek() == '-') {
                    advance();
                    tokens.push_back({TokenKind::MinusMinus, "--", loc});
                } else if (peek() == '=') {
                    advance();
                    tokens.push_back({TokenKind::MinusEqual, "-=", loc});
                } else {
                    tokens.push_back({TokenKind::Minus, "-", loc});
                }
                break;
            case '*':
                if (peek() == '=') {
                    advance();
                    tokens.push_back({TokenKind::StarEqual, "*=", loc});
                } else {
                    tokens.push_back({TokenKind::Star, "*", loc});
                }
                break;
            case '/':
                if (peek() == '=') {
                    advance();
                    tokens.push_back({TokenKind::SlashEqual, "/=", loc});
                } else {
                    tokens.push_back({TokenKind::Slash, "/", loc});
                }
                break;
            case '%':
                if (peek() == '=') {
                    advance();
                    tokens.push_back({TokenKind::PercentEqual, "%=", loc});
                } else {
                    tokens.push_back({TokenKind::Percent, "%", loc});
                }
                break;
            case '=':
                if (peek() == '=') {
                    advance();
                    tokens.push_back({TokenKind::EqualEqual, "==", loc});
                } else {
                    tokens.push_back({TokenKind::Equal, "=", loc});
                }
                break;
            case '!':
                if (peek() == '=') {
                    advance();
                    tokens.push_back({TokenKind::BangEqual, "!=", loc});
                } else {
                    tokens.push_back({TokenKind::Bang, "!", loc});
                }
                break;
            case '<':
                if (peek() == '=') {
                    advance();
                    tokens.push_back({TokenKind::LessEqual, "<=", loc});
                } else {
                    tokens.push_back({TokenKind::Less, "<", loc});
                }
                break;
            case '>':
                if (peek() == '=') {
                    advance();
                    tokens.push_back({TokenKind::GreaterEqual, ">=", loc});
                } else {
                    tokens.push_back({TokenKind::Greater, ">", loc});
                }
                break;
            case '&':
                if (peek() == '&') {
                    advance();
                    tokens.push_back({TokenKind::AndAnd, "&&", loc});
                } else {
                    throw LexError(loc, "unexpected character '&' (did you mean '&&'?)");
                }
                break;
            case '|':
                if (peek() == '|') {
                    advance();
                    tokens.push_back({TokenKind::OrOr, "||", loc});
                } else {
                    tokens.push_back({TokenKind::Pipe, "|", loc});
                }
                break;
            default:
                throw LexError(loc, std::string("unexpected character '") + c + "'");
        }
    }
    return tokens;
}

} // namespace cath
