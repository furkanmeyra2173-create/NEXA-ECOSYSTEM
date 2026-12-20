#include "nexa/bytecode.hpp"
#include "nexa/ir.hpp"
#include "nexa/lexer.hpp"
#include "nexa/parser.hpp"
#include "nexa/semantic.hpp"
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

namespace {
void print_node(const nexa::AstNode& node, int depth) {
    std::cout << std::string(static_cast<std::size_t>(depth * 2), ' ')
              << nexa::node_kind_name(node.kind);
    if (!node.value.empty()) std::cout << " [" << node.value << "]";
    std::cout << '\n';
    for (const auto& child : node.children) print_node(child, depth + 1);
}
}
int main(int argc, char* argv[]) {
    if (argc == 2 && std::string(argv[1]) == "--version") {
        std::cout << "NEXA Compiler 0.5.0 (C++20 bootstrap)\n";
        return 0;
    }
    if (argc < 2 || argc > 3) {
        std::cerr << "Usage: nexa <file.nexa> [--check|--ast|--tokens|--ir|--bytecode] | nexa --version\n";
        return 2;
    }
    const std::string filename = argv[1];
    const std::string mode = argc == 3 ? argv[2] : "--check";
    if (mode != "--check" && mode != "--ast" && mode != "--tokens" &&
        mode != "--ir" && mode != "--bytecode") {
        std::cerr << "error: unknown option: " << mode << '\n';
        return 2;
    }
    std::ifstream input(filename, std::ios::binary);
    if (!input) {
        std::cerr << "error: cannot open source file: " << filename << '\n';
        return 2;
    }
    const std::string source{std::istreambuf_iterator<char>(input),
                             std::istreambuf_iterator<char>()};
    nexa::Lexer lexer(source);
    auto tokens = lexer.scan();
    if (mode == "--tokens") {
        for (const auto& token : tokens)
            std::cout << token.line << ':' << token.column << "  "
                      << nexa::token_kind_name(token.kind) << "  " << token.lexeme << '\n';
        return 0;
    }
    nexa::Parser parser(std::move(tokens));
    const auto result = parser.parse();
    if (!result.success()) {
        for (const auto& error : result.errors)
            std::cerr << filename << ':' << error.line << ':' << error.column
                      << ": error: " << error.message << '\n';
        return 1;
    }
    nexa::SemanticAnalyzer semantic_analyzer;
    const auto semantic = semantic_analyzer.analyze(result.declarations);
    if (!semantic.success()) {
        for (const auto& error : semantic.errors)
            std::cerr << filename << ':' << error.line << ':' << error.column
                      << ": semantic error: " << error.message << '\n';
        return 1;
    }
    if (mode == "--ast") {
        for (const auto& node : result.declarations) print_node(node, 0);
    } else if (mode == "--ir" || mode == "--bytecode") {
        const auto ir = nexa::IRLowerer{}.lower(result.declarations);
        if (mode == "--ir") {
            std::cout << nexa::format_ir(ir);
        } else {
            const auto generated = nexa::BytecodeGenerator{}.generate(ir);
            if (!generated.success()) {
                for (const auto& error : generated.errors)
                    std::cerr << filename << ':' << error.line << ':' << error.column
                              << ": bytecode error in " << error.function << ": "
                              << error.message << " (" << error.opcode << ")\n";
                return 1;
            }
            std::cout << nexa::format_bytecode(generated.program);
        }
        return 0;
    }
    std::cout << "Syntax and semantic checks OK: " << result.declarations.size()
              << " top-level declaration(s).\n";
    return 0;
}
