#include "nexa/bytecode.hpp"
#include <sstream>
#include <unordered_map>
#include <utility>
namespace nexa {
namespace {
const std::unordered_map<std::string, BytecodeOp> opcode_map{
    {"const.int", BytecodeOp::ConstantInt}, {"const.float", BytecodeOp::ConstantFloat},
    {"const.string", BytecodeOp::ConstantString}, {"const.bool", BytecodeOp::ConstantBool},
    {"const.null", BytecodeOp::ConstantNull}, {"load", BytecodeOp::Load},
    {"store", BytecodeOp::Store}, {"declare", BytecodeOp::Declare},
    {"unary.-", BytecodeOp::Unary}, {"unary.!", BytecodeOp::Unary},
    {"unary.+", BytecodeOp::Unary}, {"binary.+", BytecodeOp::Binary},
    {"binary.-", BytecodeOp::Binary}, {"binary.*", BytecodeOp::Binary},
    {"binary./", BytecodeOp::Binary}, {"binary.%", BytecodeOp::Binary},
    {"binary.==", BytecodeOp::Binary}, {"binary.!=", BytecodeOp::Binary},
    {"binary.<", BytecodeOp::Binary}, {"binary.<=", BytecodeOp::Binary},
    {"binary.>", BytecodeOp::Binary}, {"binary.>=", BytecodeOp::Binary},
    {"call", BytecodeOp::Call}, {"load.member", BytecodeOp::LoadMember},
    {"store.member", BytecodeOp::StoreMember}, {"load.index", BytecodeOp::LoadIndex},
    {"store.index", BytecodeOp::StoreIndex}, {"parameter", BytecodeOp::Parameter},
    {"jump", BytecodeOp::Jump}, {"jump.if.false", BytecodeOp::JumpIfFalse},
    {"ret", BytecodeOp::Return}
};
}
BytecodeResult BytecodeGenerator::generate(const IRModule& module) const {
    BytecodeResult result;
    result.program.name = module.name;
    for (const auto& type : module.types) result.program.types.push_back({type.name, type.is_class});
    for (const auto& function : module.functions) {
        BytecodeFunction output;
        output.name = function.name;
        output.parameters = function.parameters;
        output.return_type = function.return_type;
        for (const auto& instruction : function.instructions) {
            const auto found = opcode_map.find(instruction.opcode);
            if (found == opcode_map.end()) {
                result.errors.push_back({function.name, instruction.opcode, instruction.line,
                    instruction.column, "Unsupported IR opcode during bytecode generation"});
                continue;
            }
            output.code.push_back({found->second, instruction.opcode, instruction.result,
                instruction.operands, instruction.line, instruction.column});
        }
        result.program.functions.push_back(std::move(output));
    }
    return result;
}
std::string_view bytecode_op_name(BytecodeOp opcode) {
    switch (opcode) {
    case BytecodeOp::ConstantInt: return "CONST_INT";
    case BytecodeOp::ConstantFloat: return "CONST_FLOAT";
    case BytecodeOp::ConstantString: return "CONST_STRING";
    case BytecodeOp::ConstantBool: return "CONST_BOOL";
    case BytecodeOp::ConstantNull: return "CONST_NULL";
    case BytecodeOp::Load: return "LOAD";
    case BytecodeOp::Store: return "STORE";
    case BytecodeOp::Declare: return "DECLARE";
    case BytecodeOp::Unary: return "UNARY";
    case BytecodeOp::Binary: return "BINARY";
    case BytecodeOp::Call: return "CALL";
    case BytecodeOp::LoadMember: return "LOAD_MEMBER";
    case BytecodeOp::StoreMember: return "STORE_MEMBER";
    case BytecodeOp::LoadIndex: return "LOAD_INDEX";
    case BytecodeOp::StoreIndex: return "STORE_INDEX";
    case BytecodeOp::Parameter: return "PARAMETER";
    case BytecodeOp::Jump: return "JUMP";
    case BytecodeOp::JumpIfFalse: return "JUMP_IF_FALSE";
    case BytecodeOp::Return: return "RETURN";
    }
    return "UNKNOWN";
}
std::string format_bytecode(const BytecodeProgram& program) {
    std::ostringstream out;
    out << "NEXA BYTECODE 0.2\nprogram " << program.name << '\n';
    for (const auto& type : program.types)
        out << (type.is_class ? "class " : "object ") << type.name << '\n';
    for (const auto& function : program.functions) {
        out << "\nfunction @" << function.name << " (";
        for (std::size_t i = 0; i < function.parameters.size(); ++i) {
            if (i) out << ", ";
            out << function.parameters[i];
        }
        out << ") -> " << function.return_type << '\n';
        for (std::size_t pc = 0; pc < function.code.size(); ++pc) {
            const auto& instruction = function.code[pc];
            out << "  " << pc << ": ";
            if (!instruction.result.empty()) out << instruction.result << " = ";
            out << bytecode_op_name(instruction.opcode);
            if (!instruction.operation.empty()) out << " [" << instruction.operation << ']';
            for (const auto& operand : instruction.operands) out << ' ' << operand;
            out << "  ; " << instruction.line << ':' << instruction.column << '\n';
        }
    }
    return out.str();
}
}
