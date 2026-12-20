#include "nexa/lexer.hpp"
#include <cstdlib>
#include <iostream>
#include <string_view>
#include <vector>

namespace {
void require(bool condition, std::string_view message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(1);
    }
}
}
int main() {
    {
        nexa::Lexer lexer("let title = \"NEXA\"; // comment\nvar count = 42");
        const auto tokens = lexer.scan();
        const std::vector<nexa::TokenKind> expected{
            nexa::TokenKind::Let, nexa::TokenKind::Identifier, nexa::TokenKind::Equal,
            nexa::TokenKind::String, nexa::TokenKind::Semicolon, nexa::TokenKind::Var,
            nexa::TokenKind::Identifier, nexa::TokenKind::Equal, nexa::TokenKind::Number,
            nexa::TokenKind::EndOfFile
        };
        require(tokens.size() == expected.size(), "token count");
        for (std::size_t i = 0; i < expected.size(); ++i)
            require(tokens[i].kind == expected[i], "token kind and order");
    }
    {
        nexa::Lexer lexer("func function class object true false null -> == != <= >=");
        const auto tokens = lexer.scan();
        const std::vector<nexa::TokenKind> expected{
            nexa::TokenKind::Func, nexa::TokenKind::Function, nexa::TokenKind::Class,
            nexa::TokenKind::Object, nexa::TokenKind::True, nexa::TokenKind::False,
            nexa::TokenKind::Null, nexa::TokenKind::Arrow, nexa::TokenKind::EqualEqual,
            nexa::TokenKind::BangEqual, nexa::TokenKind::LessEqual,
            nexa::TokenKind::GreaterEqual, nexa::TokenKind::EndOfFile
        };
        require(tokens.size() == expected.size(), "keyword/operator token count");
        for (std::size_t i = 0; i < expected.size(); ++i)
            require(tokens[i].kind == expected[i], "keyword/operator token kind");
    }
    {
        nexa::Lexer lexer("\"unfinished");
        const auto tokens = lexer.scan();
        require(tokens.size() == 2, "unterminated string produces one error token");
        require(tokens.front().kind == nexa::TokenKind::Invalid, "unterminated string is invalid");
    }
    std::cout << "All NEXA lexer tests passed.\n";
    return 0;
}
