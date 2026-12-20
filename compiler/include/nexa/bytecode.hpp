#pragma once
#include "nexa/ir.hpp"
#include <cstddef>
#include <string>
#include <vector>
namespace nexa {
enum class BytecodeOp {
    ConstantInt, ConstantFloat, ConstantString, ConstantBool, ConstantNull,
    Load, Store, Declare, Unary, Binary, Call,
    LoadMember, StoreMember, LoadIndex, StoreIndex, Parameter, Jump, JumpIfFalse, Return
};
struct BytecodeInstruction {
    BytecodeOp opcode;
    std::string operation;
    std::string result;
    std::vector<std::string> operands;
    std::size_t line{1};
    std::size_t column{1};
};
struct BytecodeFunction {
    std::string name;
    std::vector<std::string> parameters;
    std::string return_type{"Void"};
    std::vector<BytecodeInstruction> code;
};
struct BytecodeType { std::string name; bool is_class{true}; };
struct BytecodeProgram {
    std::string name{"NEXA.module"};
    std::vector<BytecodeType> types;
    std::vector<BytecodeFunction> functions;
};
struct BytecodeError {
    std::string function;
    std::string opcode;
    std::size_t line{1};
    std::size_t column{1};
    std::string message;
};
struct BytecodeResult {
    BytecodeProgram program;
    std::vector<BytecodeError> errors;
    [[nodiscard]] bool success() const { return errors.empty(); }
};
class BytecodeGenerator {
public:
    [[nodiscard]] BytecodeResult generate(const IRModule& module) const;
};
[[nodiscard]] std::string_view bytecode_op_name(BytecodeOp opcode);
[[nodiscard]] std::string format_bytecode(const BytecodeProgram& program);
}
