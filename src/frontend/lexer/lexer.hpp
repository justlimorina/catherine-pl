#pragma once

#include "frontend/lexer/token.hpp"
#include <stdexcept>
#include <string>
#include <vector>

namespace cath {

class LexError : public std::runtime_error {
public:
    LexError(const SourceLoc& loc, const std::string& message)
        : std::runtime_error(loc.format() + ": lex error: " + message), loc_(loc) {}

    const SourceLoc& loc() const { return loc_; }

private:
    SourceLoc loc_;
};

class Lexer {
public:
    Lexer(std::string source, std::string filename = "<input>");

    std::vector<Token> tokenize();

private:
    char peek(size_t offset = 0) const;
    char advance();
    bool isAtEnd() const;
    SourceLoc currentLoc() const;

    void skipWhitespaceAndComments();
    Token lexString(bool continuation);
    Token lexNumber();
    Token lexIdentOrKeyword();

    std::string source_;
    std::string filename_;
    size_t pos_ = 0;
    int line_ = 1;
    int col_ = 1;
    std::vector<int> interp_brace_depths_;
};

} // namespace cath
