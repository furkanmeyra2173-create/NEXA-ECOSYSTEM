#include "nexa/bytecode.hpp"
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
    require(parsed.success(), "source parses before bytecode generation");
    const auto ir = nexa::IRLowerer{}.lower(parsed.declarations);
    const auto generated = nexa::BytecodeGenerator{}.generate(ir);
    require(generated.success(), "all generated IR operations map to bytecode");
    require(generated.program.functions.size() == 2, "functions are preserved");
    require(generated.program.functions[1].name == "add", "function name is preserved");
    bool has_binary = false, has_call = false, has_return = false;
    for (const auto& fn : generated.program.functions) for (const auto& instruction : fn.code) {
        has_binary = has_binary || instruction.opcode == nexa::BytecodeOp::Binary;
        has_call = has_call || instruction.opcode == nexa::BytecodeOp::Call;
        has_return = has_return || instruction.opcode == nexa::BytecodeOp::Return;
    }
    require(has_binary, "binary IR operation maps to bytecode");
    require(has_call, "call IR operation maps to bytecode");
    require(has_return, "return IR operation maps to bytecode");
    const auto text = nexa::format_bytecode(generated.program);
    require(text.find("NEXA BYTECODE 0.2") != std::string::npos, "bytecode header is emitted");
    require(text.find("BINARY") != std::string::npos, "bytecode instructions are formatted");
    std::cout << "All NEXA bytecode generator tests passed.\n";
    return 0;
}
