#include "nexa/lexer.hpp"
#include "nexa/parser.hpp"
#include "nexa/semantic.hpp"
#include <cstdlib>
#include <iostream>
#include <string_view>

namespace {
void require(bool condition, std::string_view message) {
    if (!condition) { std::cerr << "FAILED: " << message << '\n'; std::exit(1); }
}
nexa::SemanticResult analyze(std::string_view source) {
    nexa::Lexer lexer(source);
    nexa::Parser parser(lexer.scan());
    const auto parsed = parser.parse();
    if (!parsed.success()) {
        std::cerr << "Parser error in semantic test input.\n";
        std::exit(1);
    }
    nexa::SemanticAnalyzer analyzer;
    return analyzer.analyze(parsed.declarations);
}
}
int main() {
    require(analyze("let name: String = \"NEXA\"; var count: Int = 1; count = 2;").success(),
            "valid declarations and mutable assignment");
    require(!analyze("let score = 10; score = 11;").success(),
            "immutable let assignment is rejected");
    require(!analyze("var score: Int = \"ten\";").success(),
            "incompatible initializer is rejected");
    require(!analyze("print(missingValue);").success(),
            "undefined identifier is rejected");
    require(!analyze("func add(a: Int, b: Int) -> Int { a + b } add(1);").success(),
            "wrong function argument count is rejected");
    require(!analyze("var value: Int = 1; value = \"text\";").success(),
            "incompatible assignment is rejected");
    require(!analyze("let item = 1; let item = 2;").success(),
            "duplicate declaration in same scope is rejected");
    require(analyze("func greet(name: String) { print(name) } greet(\"Ada\");").success(),
            "function parameters and builtin print resolve");
    require(analyze("var n = 0; for (var i = 0; i < 3; i = i + 1) { if (i == 1) { continue; } n = n + i; }").success(),
            "for loop and loop-control statements are semantically valid");
    require(!analyze("break;").success(), "break outside a loop is rejected");
    require(!analyze("continue;").success(), "continue outside a loop is rejected");
    require(!analyze("while (true) { func invalid() { break; } }").success(),
            "loop control cannot escape into a nested function");
    require(analyze("func pick(n: Int) -> Int { if (n > 0) { return n; } return 0; }").success(),
            "typed functions accept compatible explicit return values");
    require(analyze("func stop() { return; }").success(),
            "Void functions accept valueless return");
    require(!analyze("return 1;").success(), "return outside a function is rejected");
    require(!analyze("func wrong() -> Int { return; }").success(),
            "non-Void functions reject valueless return");
    require(!analyze("func wrong() -> Int { return \"text\"; }").success(),
            "return type mismatch is rejected");
    require(!analyze("func wrong() { return 1; }").success(),
            "Void functions reject returned values");
    require(analyze("var a = true && !false; if (a || false) { print(a); }").success(),
            "boolean logical operators and conditions are valid");
    require(!analyze("var invalid = 1 && true;").success(),
            "logical operators reject non-Bool operands");
    require(!analyze("if (1) { print(1); }").success(),
            "if conditions reject non-Bool values");
    require(!analyze("while (\"yes\") { break; }").success(),
            "while conditions reject non-Bool values");
    require(!analyze("let missingType: Imaginary = 1;").success(),
            "unknown declared type is rejected");
    std::cout << "All NEXA semantic tests passed.\n";
    return 0;
}
