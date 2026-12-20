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
    require(analyze("var outer = 1; { var inner = outer; }").success(),
            "nested scope can access parent scope");
    require(!analyze("let missingType: Imaginary = 1;").success(),
            "unknown declared type is rejected");
    std::cout << "All NEXA semantic tests passed.\n";
    return 0;
}
