#include "nexa/lexer.hpp"
#include <cctype>
#include <unordered_map>

namespace nexa {
namespace {
const std::unordered_map<std::string_view, TokenKind> keywords{
    {"let", TokenKind::Let}, {"var", TokenKind::Var},
    {"func", TokenKind::Func}, {"function", TokenKind::Function},
    {"class", TokenKind::Class}, {"object", TokenKind::Object},
    {"true", TokenKind::True}, {"false", TokenKind::False},
    {"null", TokenKind::Null}, {"if", TokenKind::If}, {"else", TokenKind::Else}, {"while", TokenKind::While},
    {"for", TokenKind::For}, {"break", TokenKind::Break}, {"continue", TokenKind::Continue}, {"return", TokenKind::Return}
};
bool is_alpha(char c) {
    return std::isalpha(static_cast<unsigned char>(c)) != 0 || c == '_';
}
bool is_digit(char c) {
    return std::isdigit(static_cast<unsigned char>(c)) != 0;
}
bool is_alphanumeric(char c) { return is_alpha(c) || is_digit(c); }
}

Lexer::Lexer(std::string_view source) : source_(source) {}
bool Lexer::is_at_end() const { return current_ >= source_.size(); }
char Lexer::advance() {
    const char c = source_[current_++];
    if (c == '\n') { ++line_; column_ = 1; } else { ++column_; }
    return c;
}
char Lexer::peek() const { return is_at_end() ? '\0' : source_[current_]; }
char Lexer::peek_next() const {
    return current_ + 1 >= source_.size() ? '\0' : source_[current_ + 1];
}
bool Lexer::match(char expected) {
    if (is_at_end() || source_[current_] != expected) return false;
    advance();
    return true;
}
void Lexer::add(std::vector<Token>& tokens, TokenKind kind) {
    tokens.push_back({kind, std::string(source_.substr(start_, current_ - start_)),
                      token_line_, token_column_});
}
void Lexer::skip_whitespace_and_comments() {
    for (;;) {
        const char c = peek();
        if (c == ' ' || c == '\r' || c == '\t' || c == '\n') advance();
        else if (c == '/' && peek_next() == '/') {
            while (peek() != '\n' && !is_at_end()) advance();
        } else return;
    }
}
void Lexer::scan_identifier(std::vector<Token>& tokens) {
    while (is_alphanumeric(peek())) advance();
    const auto text = source_.substr(start_, current_ - start_);
    const auto found = keywords.find(text);
    add(tokens, found == keywords.end() ? TokenKind::Identifier : found->second);
}
void Lexer::scan_number(std::vector<Token>& tokens) {
    while (is_digit(peek())) advance();
    if (peek() == '.' && is_digit(peek_next())) {
        advance();
        while (is_digit(peek())) advance();
    }
    add(tokens, TokenKind::Number);
}
void Lexer::scan_string(std::vector<Token>& tokens) {
    while (!is_at_end() && peek() != '"') {
        if (peek() == '\n') { add(tokens, TokenKind::Invalid); return; }
        if (peek() == '\\' && peek_next() != '\0') advance();
        advance();
    }
    if (is_at_end()) { add(tokens, TokenKind::Invalid); return; }
    advance();
    add(tokens, TokenKind::String);
}
void Lexer::scan_token(std::vector<Token>& tokens) {
    const char c = advance();
    switch (c) {
    case '(': add(tokens, TokenKind::LeftParen); break;
    case ')': add(tokens, TokenKind::RightParen); break;
    case '{': add(tokens, TokenKind::LeftBrace); break;
    case '}': add(tokens, TokenKind::RightBrace); break;
    case '[': add(tokens, TokenKind::LeftBracket); break;
    case ']': add(tokens, TokenKind::RightBracket); break;
    case ',': add(tokens, TokenKind::Comma); break;
    case '.': add(tokens, TokenKind::Dot); break;
    case ':': add(tokens, TokenKind::Colon); break;
    case ';': add(tokens, TokenKind::Semicolon); break;
    case '+': add(tokens, TokenKind::Plus); break;
    case '-': add(tokens, match('>') ? TokenKind::Arrow : TokenKind::Minus); break;
    case '*': add(tokens, TokenKind::Star); break;
    case '/': add(tokens, TokenKind::Slash); break;
    case '%': add(tokens, TokenKind::Percent); break;
    case '=': add(tokens, match('=') ? TokenKind::EqualEqual : TokenKind::Equal); break;
    case '!': add(tokens, match('=') ? TokenKind::BangEqual : TokenKind::Bang); break;
    case '&': add(tokens, match('&') ? TokenKind::AndAnd : TokenKind::Invalid); break;
    case '|': add(tokens, match('|') ? TokenKind::OrOr : TokenKind::Invalid); break;
    case '<': add(tokens, match('=') ? TokenKind::LessEqual : TokenKind::Less); break;
    case '>': add(tokens, match('=') ? TokenKind::GreaterEqual : TokenKind::Greater); break;
    case '"': scan_string(tokens); break;
    default:
        if (is_alpha(c)) scan_identifier(tokens);
        else if (is_digit(c)) scan_number(tokens);
        else add(tokens, TokenKind::Invalid);
        break;
    }
}
std::vector<Token> Lexer::scan() {
    std::vector<Token> tokens;
    while (!is_at_end()) {
        skip_whitespace_and_comments();
        if (is_at_end()) break;
        start_ = current_; token_line_ = line_; token_column_ = column_;
        scan_token(tokens);
    }
    tokens.push_back({TokenKind::EndOfFile, "", line_, column_});
    return tokens;
}
std::string_view token_kind_name(TokenKind kind) {
    switch (kind) {
    case TokenKind::Identifier: return "Identifier";
    case TokenKind::Number: return "Number";
    case TokenKind::String: return "String";
    case TokenKind::Let: return "Let";
    case TokenKind::Var: return "Var";
    case TokenKind::Func: return "Func";
    case TokenKind::Function: return "Function";
    case TokenKind::Class: return "Class";
    case TokenKind::Object: return "Object";
    case TokenKind::True: return "True";
    case TokenKind::False: return "False";
    case TokenKind::Null: return "Null";
    case TokenKind::If: return "If";
    case TokenKind::Else: return "Else";
    case TokenKind::While: return "While";
    case TokenKind::For: return "For";
    case TokenKind::Break: return "Break";
    case TokenKind::Continue: return "Continue";
    case TokenKind::Return: return "Return";
    case TokenKind::LeftParen: return "LeftParen";
    case TokenKind::RightParen: return "RightParen";
    case TokenKind::LeftBrace: return "LeftBrace";
    case TokenKind::RightBrace: return "RightBrace";
    case TokenKind::LeftBracket: return "LeftBracket";
    case TokenKind::RightBracket: return "RightBracket";
    case TokenKind::Comma: return "Comma";
    case TokenKind::Dot: return "Dot";
    case TokenKind::Colon: return "Colon";
    case TokenKind::Semicolon: return "Semicolon";
    case TokenKind::Plus: return "Plus";
    case TokenKind::Minus: return "Minus";
    case TokenKind::Star: return "Star";
    case TokenKind::Slash: return "Slash";
    case TokenKind::Percent: return "Percent";
    case TokenKind::Equal: return "Equal";
    case TokenKind::EqualEqual: return "EqualEqual";
    case TokenKind::Bang: return "Bang";
    case TokenKind::BangEqual: return "BangEqual";
    case TokenKind::AndAnd: return "AndAnd";
    case TokenKind::OrOr: return "OrOr";
    case TokenKind::Less: return "Less";
    case TokenKind::LessEqual: return "LessEqual";
    case TokenKind::Greater: return "Greater";
    case TokenKind::GreaterEqual: return "GreaterEqual";
    case TokenKind::Arrow: return "Arrow";
    case TokenKind::EndOfFile: return "EndOfFile";
    case TokenKind::Invalid: return "Invalid";
    }
    return "Unknown";
}
}
