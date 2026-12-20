#include "nexa/ir.hpp"
#include "nexa/lexer.hpp"
#include "nexa/parser.hpp"
#include <cstdlib>
#include <iostream>
#include <string>
#include <string_view>
namespace {
void require(bool condition, std::string_view message) {
    if (!condition) { std::cerr << "FAILED: " << message << '\n'; std::exit(1); }
}
}
int main() {
    const std::string source =
        "let start: Int = 2; var total = start + 3; "
        "func add(a: Int, b: Int) -> Int { a + b } print(total);";
    nexa::Lexer lexer(source);
    nexa::Parser parser(lexer.scan());
    const auto parsed = parser.parse();
    require(parsed.success(), "source parses before IR lowering");
    const auto module = nexa::IRLowerer{}.lower(parsed.declarations);
    require(module.functions.size() == 2, "module initializer and function are emitted");
    require(module.functions[1].name == "add", "function name is preserved");
    require(module.functions[1].parameters.size() == 2, "function parameters are preserved");
    require(module.functions[1].return_type == "Int", "function return type is preserved");
    bool has_add = false, has_call = false, has_declare = false;
    for (const auto& fn : module.functions) for (const auto& instruction : fn.instructions) {
        has_add = has_add || instruction.opcode == "binary.+";
        has_call = has_call || instruction.opcode == "call";
        has_declare = has_declare || instruction.opcode == "declare";
    }
    require(has_add, "arithmetic is lowered to three-address IR");
    require(has_call, "function calls are lowered");
    require(has_declare, "variable declarations are lowered");
    const auto rendered = nexa::format_ir(module);
    require(rendered.find("func @add") != std::string::npos, "IR formatter prints functions");
    require(rendered.find("binary.+") != std::string::npos, "IR formatter prints instructions");
    std::cout << "All NEXA IR tests passed.\n";
    return 0;
}
