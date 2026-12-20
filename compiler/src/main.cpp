#include "nexa/lexer.hpp"
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

int main(int argc, char* argv[]) {
    if (argc == 2 && std::string(argv[1]) == "--version") {
        std::cout << "NEXA Compiler 0.1.0 (C++20 bootstrap)\n";
        return 0;
    }
    if (argc != 2) {
        std::cerr << "Usage: nexa <file.nexa> | nexa --version\n";
        return 2;
    }
    std::ifstream input(argv[1], std::ios::binary);
    if (!input) {
        std::cerr << "error: cannot open source file: " << argv[1] << '\n';
        return 2;
    }
    const std::string source{std::istreambuf_iterator<char>(input),
                             std::istreambuf_iterator<char>()};
    nexa::Lexer lexer(source);
    const auto tokens = lexer.scan();
    bool has_error = false;
    for (const auto& token : tokens) {
        if (token.kind == nexa::TokenKind::Invalid) {
            has_error = true;
            std::cerr << argv[1] << ':' << token.line << ':' << token.column
                      << ": error: invalid token [" << token.lexeme << "]\n";
        } else if (token.kind != nexa::TokenKind::EndOfFile) {
            std::cout << token.line << ':' << token.column << "  "
                      << nexa::token_kind_name(token.kind) << "  "
                      << token.lexeme << '\n';
        }
    }
    return has_error ? 1 : 0;
}
