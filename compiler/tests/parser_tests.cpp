#include "nexa/lexer.hpp"
#include "nexa/parser.hpp"
#include <cstdlib>
#include <iostream>
#include <string_view>

namespace {
void require(bool condition, std::string_view message) {
    if (!condition) { std::cerr << "FAILED: " << message << '\n'; std::exit(1); }
}
nexa::ParseResult parse(std::string_view source) {
    nexa::Lexer lexer(source);
    nexa::Parser parser(lexer.scan());
    return parser.parse();
}
}
int main() {
    {
        const auto result = parse("let title: String = \"NEXA\"; var count = 2 + 3 * 4");
        require(result.success(), "typed and inferred variable declarations parse");
        require(result.declarations.size() == 2, "two variable declarations");
        require(result.declarations[0].kind == nexa::NodeKind::VariableDeclaration, "let AST node");
        require(result.declarations[1].children.back().kind == nexa::NodeKind::BinaryExpression,
                "operator expression AST node");
    }
    {
        const auto result = parse("func add(a: Int, b: Int) -> Int { a + b } function main() { print(add(1, 2)) }");
        require(result.success(), "functions, parameters, blocks and calls parse");
        require(result.declarations.size() == 2, "two function declarations");
        require(result.declarations[0].kind == nexa::NodeKind::FunctionDeclaration, "function AST node");
    }
    {
        const auto result = parse("class Player { var health = 100 } object Config { let name = \"test\" }");
        require(result.success(), "class and object declarations parse");
        require(result.declarations.size() == 2, "two type declarations");
    }
    {
        const auto result = parse("var n = 0; while (n < 3) { n = n + 1; } if (n == 3) { print(n); } else { print(0); }");
        require(result.success(), "if else and while statements parse");
        require(result.declarations.size() == 3, "control flow statements become top-level AST nodes");
        require(result.declarations[1].kind == nexa::NodeKind::WhileStatement, "while AST node");
        require(result.declarations[2].kind == nexa::NodeKind::IfStatement, "if AST node");
    }
    {
        const auto result = parse("var sum = 0; for (var i = 0; i < 5; i = i + 1) { if (i == 2) { continue; } if (i == 4) { break; } sum = sum + i; }");
        require(result.success(), "for, break and continue statements parse");
        require(result.declarations.size() == 2, "for test declarations parse at top level");
        require(result.declarations[1].kind == nexa::NodeKind::ForStatement, "for AST node");
        require(result.declarations[1].children.size() == 4, "for AST stores initializer, condition, increment and body");
    }
    {
        const auto result = parse("func choose(n: Int) -> Int { if (n > 0) { return n; } return 0; }");
        require(result.success(), "return statements parse inside function bodies");
        const auto& body = result.declarations[0].children.back();
        require(body.children[0].children[1].children[0].kind == nexa::NodeKind::ReturnStatement,
                "return inside a conditional becomes a ReturnStatement");
        require(body.children[1].kind == nexa::NodeKind::ReturnStatement,
                "direct return becomes a ReturnStatement");
    }
    {
        const auto result = parse("var a = true || false && !false;");
        require(result.success(), "logical operators parse");
        const auto& expression = result.declarations[0].children.back();
        require(expression.kind == nexa::NodeKind::BinaryExpression && expression.value == "||",
                "logical OR has lower precedence than AND");
        require(expression.children[1].kind == nexa::NodeKind::BinaryExpression &&
                expression.children[1].value == "&&", "logical AND precedence is correct");
    }
    {
        const auto result = parse("let = 42");
        require(!result.success(), "invalid declaration reports syntax error");
        require(!result.errors.empty() && result.errors[0].line == 1, "syntax error has source location");
    }
    std::cout << "All NEXA parser tests passed.\n";
    return 0;
}
