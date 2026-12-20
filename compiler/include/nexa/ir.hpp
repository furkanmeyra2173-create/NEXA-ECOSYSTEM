#pragma once
#include "nexa/parser.hpp"
#include <cstddef>
#include <string>
#include <vector>

namespace nexa {
struct IRInstruction {
    std::string opcode;
    std::string result;
    std::vector<std::string> operands;
    std::size_t line{1};
    std::size_t column{1};
};
struct IRFunction {
    std::string name;
    std::vector<std::string> parameters;
    std::string return_type{"Void"};
    std::vector<IRInstruction> instructions;
};
struct IRType {
    std::string name;
    bool is_class{true};
};
struct IRModule {
    std::string name{"NEXA.module"};
    std::vector<IRType> types;
    std::vector<IRFunction> functions;
};
class IRLowerer {
public:
    [[nodiscard]] IRModule lower(const std::vector<AstNode>& declarations);
};
[[nodiscard]] std::string format_ir(const IRModule& module);
}
