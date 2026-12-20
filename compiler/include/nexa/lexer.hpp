#pragma once
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace nexa {
enum class TokenKind {
    Identifier, Number, String, Let, Var, Func, Function, Class, Object,
    True, False, Null, If, Else, While, For, Break, Continue, Return, LeftParen, RightParen, LeftBrace, RightBrace,
    LeftBracket, RightBracket, Comma, Dot, Colon, Semicolon, Plus, Minus,
    Star, Slash, Percent, Equal, EqualEqual, Bang, BangEqual, AndAnd, OrOr, Less,
    LessEqual, Greater, GreaterEqual, Arrow, EndOfFile, Invalid
};

struct Token {
    TokenKind kind;
    std::string lexeme;
    std::size_t line;
    std::size_t column;
};

class Lexer {
public:
    explicit Lexer(std::string_view source);
    [[nodiscard]] std::vector<Token> scan();
private:
    std::string_view source_;
    std::size_t start_{0}, current_{0}, line_{1}, column_{1};
    std::size_t token_line_{1}, token_column_{1};
    [[nodiscard]] bool is_at_end() const;
    char advance();
    [[nodiscard]] char peek() const;
    [[nodiscard]] char peek_next() const;
    bool match(char expected);
    void skip_whitespace_and_comments();
    void scan_token(std::vector<Token>& tokens);
    void scan_identifier(std::vector<Token>& tokens);
    void scan_number(std::vector<Token>& tokens);
    void scan_string(std::vector<Token>& tokens);
    void add(std::vector<Token>& tokens, TokenKind kind);
};
[[nodiscard]] std::string_view token_kind_name(TokenKind kind);
}
