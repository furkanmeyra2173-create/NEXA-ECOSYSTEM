#include "nexa/vm.hpp"
#include <cmath>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <unordered_map>
#include <utility>
namespace nexa {
namespace {
using Locals = std::unordered_map<std::string, RuntimeValue>;
bool is_number(const RuntimeValue& v) {
    return std::holds_alternative<std::int64_t>(v) || std::holds_alternative<double>(v);
}
bool checked_add(std::int64_t a, std::int64_t b, std::int64_t& out) {
    constexpr auto min = std::numeric_limits<std::int64_t>::min();
    constexpr auto max = std::numeric_limits<std::int64_t>::max();
    if ((b > 0 && a > max - b) || (b < 0 && a < min - b)) return false;
    out = a + b; return true;
}
bool checked_subtract(std::int64_t a, std::int64_t b, std::int64_t& out) {
    constexpr auto min = std::numeric_limits<std::int64_t>::min();
    constexpr auto max = std::numeric_limits<std::int64_t>::max();
    if ((b < 0 && a > max + b) || (b > 0 && a < min + b)) return false;
    out = a - b; return true;
}
bool checked_multiply(std::int64_t a, std::int64_t b, std::int64_t& out) {
    constexpr auto min = std::numeric_limits<std::int64_t>::min();
    constexpr auto max = std::numeric_limits<std::int64_t>::max();
    if (a == 0 || b == 0) { out = 0; return true; }
    if ((a == -1 && b == min) || (b == -1 && a == min)) return false;
    if (a > 0) {
        if ((b > 0 && a > max / b) || (b < 0 && b < min / a)) return false;
    } else {
        if ((b > 0 && a < min / b) || (b < 0 && a < max / b)) return false;
    }
    out = a * b; return true;
}
double as_double(const RuntimeValue& v) {
    if (const auto* i = std::get_if<std::int64_t>(&v)) return static_cast<double>(*i);
    if (const auto* d = std::get_if<double>(&v)) return *d;
    return 0.0;
}
bool truthy(const RuntimeValue& v) {
    if (std::holds_alternative<std::monostate>(v)) return false;
    if (const auto* b = std::get_if<bool>(&v)) return *b;
    if (const auto* i = std::get_if<std::int64_t>(&v)) return *i != 0;
    if (const auto* d = std::get_if<double>(&v)) return *d != 0.0;
    if (const auto* s = std::get_if<std::string>(&v)) return !s->empty();
    return false;
}
std::string decode_string(const std::string& raw) {
    if (raw.size() < 2) return raw;
    std::string value;
    for (std::size_t i = 1; i + 1 < raw.size(); ++i) {
        if (raw[i] == '\\' && i + 2 < raw.size()) {
            ++i;
            switch (raw[i]) {
            case 'n': value.push_back('\n'); break;
            case 't': value.push_back('\t'); break;
            case 'r': value.push_back('\r'); break;
            case '"': value.push_back('"'); break;
            case '\\': value.push_back('\\'); break;
            default: value.push_back(raw[i]); break;
            }
        } else value.push_back(raw[i]);
    }
    return value;
}
bool equal_value(const RuntimeValue& a, const RuntimeValue& b) {
    if (is_number(a) && is_number(b)) return as_double(a) == as_double(b);
    if (a.index() != b.index()) return false;
    return a == b;
}
class Executor {
public:
    Executor(const BytecodeProgram& program, std::ostream& output,
             std::size_t instruction_limit, std::size_t recursion_limit,
             std::size_t values_per_frame_limit)
        : output_(output), instruction_limit_(instruction_limit), recursion_limit_(recursion_limit),
          values_per_frame_limit_(values_per_frame_limit) {
        for (const auto& fn : program.functions) functions_.emplace(fn.name, &fn);
    }
    VMResult run() {
        const auto entry = functions_.find("__module_init");
        if (entry == functions_.end())
            return {false, {}, {{"__module_init", 1, 1, "Missing __module_init entry function"}}};
        auto value = call(*entry->second, {}, 0);
        if (!errors_.empty()) return {false, {}, std::move(errors_)};
        return {true, std::move(value), {}};
    }
private:
    std::ostream& output_;
    std::size_t instruction_limit_;
    std::size_t recursion_limit_;
    std::size_t values_per_frame_limit_;
    std::size_t executed_{0};
    std::unordered_map<std::string, const BytecodeFunction*> functions_;
    Locals globals_;
    std::vector<RuntimeError> errors_;
    bool failed_{false};
    void report(const BytecodeFunction& fn, const BytecodeInstruction& ins, const std::string& message) {
        errors_.push_back({fn.name, ins.line, ins.column, message});
        failed_ = true;
    }
    RuntimeValue resolve(const std::string& name, const Locals& locals,
                         const BytecodeFunction& fn, const BytecodeInstruction& ins) {
        if (name == "undef") return std::monostate{};
        const auto local = locals.find(name);
        if (local != locals.end()) return local->second;
        const auto global = globals_.find(name);
        if (global != globals_.end()) return global->second;
        report(fn, ins, "Unknown runtime value '" + name + "'");
        return {};
    }
    RuntimeValue call(const BytecodeFunction& fn, const std::vector<RuntimeValue>& args,
                      std::size_t depth) {
        if (depth >= recursion_limit_) {
            errors_.push_back({fn.name, 1, 1, "Maximum function recursion depth exceeded"});
            failed_ = true; return {};
        }
        if (args.size() != fn.parameters.size()) {
            errors_.push_back({fn.name, 1, 1, "Runtime argument count does not match function signature"});
            failed_ = true; return {};
        }
        Locals locals;
        if (args.size() > values_per_frame_limit_) {
            errors_.push_back({fn.name, 1, 1, "Runtime value limit exceeded in function frame"});
            failed_ = true;
            return {};
        }
        for (std::size_t i = 0; i < args.size(); ++i) locals[fn.parameters[i]] = args[i];
        for (std::size_t pc = 0; pc < fn.code.size(); ++pc) {
            const auto& ins = fn.code[pc];
            if (++executed_ > instruction_limit_) {
                report(fn, ins, "Instruction execution limit exceeded"); return {};
            }
            if (failed_) return {};
            auto operand = [&](std::size_t index) -> RuntimeValue {
                if (index >= ins.operands.size()) {
                    report(fn, ins, "Malformed bytecode: missing operand"); return {};
                }
                return resolve(ins.operands[index], locals, fn, ins);
            };
            RuntimeValue value;
            switch (ins.opcode) {
            case BytecodeOp::ConstantInt:
                try {
                    std::size_t used = 0;
                    const auto n = std::stoll(ins.operands.at(0), &used);
                    if (used != ins.operands[0].size()) throw std::invalid_argument("invalid integer");
                    value = static_cast<std::int64_t>(n);
                } catch (...) { report(fn, ins, "Invalid integer constant"); }
                break;
            case BytecodeOp::ConstantFloat:
                try {
                    std::size_t used = 0;
                    const auto n = std::stod(ins.operands.at(0), &used);
                    if (used != ins.operands[0].size()) throw std::invalid_argument("invalid float");
                    value = n;
                } catch (...) { report(fn, ins, "Invalid floating-point constant"); }
                break;
            case BytecodeOp::ConstantString:
                if (ins.operands.empty()) report(fn, ins, "Malformed string constant");
                else value = decode_string(ins.operands[0]);
                break;
            case BytecodeOp::ConstantBool:
                if (ins.operands.empty()) report(fn, ins, "Malformed boolean constant");
                else value = ins.operands[0] == "true";
                break;
            case BytecodeOp::ConstantNull: value = std::monostate{}; break;
            case BytecodeOp::Load: value = operand(0); break;
            case BytecodeOp::Declare:
                if (ins.operands.size() < 3) report(fn, ins, "Malformed DECLARE instruction");
                else {
                    value = resolve(ins.operands[2], locals, fn, ins);
                    if (fn.name == "__module_init" &&
                        ins.operands[1].rfind("__nexa_local_", 0) != 0) {
                        // Module globals live only in globals_; keeping a local
                        // copy would shadow later global assignments during loads.
                        if (!globals_.contains(ins.operands[1]) && globals_.size() >= values_per_frame_limit_) {
                            report(fn, ins, "Runtime global value limit exceeded");
                        } else globals_[ins.operands[1]] = value;
                    } else {
                        if (!locals.contains(ins.operands[1]) && locals.size() >= values_per_frame_limit_) {
                            report(fn, ins, "Runtime value limit exceeded in function frame");
                        } else locals[ins.operands[1]] = value;
                    }
                }
                break;
            case BytecodeOp::Store:
                if (ins.operands.size() < 2) report(fn, ins, "Malformed STORE instruction");
                else {
                    value = resolve(ins.operands[1], locals, fn, ins);
                    const auto& target_name = ins.operands[0];
                    if (target_name.rfind("__nexa_local_", 0) == 0) {
                        if (locals.contains(target_name)) locals[target_name] = value;
                        else report(fn, ins, "Assignment to unknown local variable '" + target_name + "'");
                    } else if (globals_.contains(target_name)) {
                        globals_[target_name] = value;
                    } else if (locals.contains(target_name)) {
                        locals[target_name] = value;
                    } else {
                        report(fn, ins, "Assignment to unknown variable '" + target_name + "'");
                    }
                }
                break;
            case BytecodeOp::Unary: {
                const auto a = operand(0);
                if (ins.operation == "unary.-" && is_number(a)) {
                    if (const auto* integer = std::get_if<std::int64_t>(&a)) {
                        if (*integer == std::numeric_limits<std::int64_t>::min())
                            report(fn, ins, "Integer overflow in negation");
                        else value = -*integer;
                    } else value = -as_double(a);
                }
                else if (ins.operation == "unary.+" && is_number(a)) value = a;
                else if (ins.operation == "unary.!") value = !truthy(a);
                else report(fn, ins, "Invalid operand for unary operator");
                break;
            }
            case BytecodeOp::Binary: {
                const auto a = operand(0), b = operand(1);
                const auto& op = ins.operation;
                if (failed_) break;
                if (op == "binary.==") value = equal_value(a, b);
                else if (op == "binary.!=") value = !equal_value(a, b);
                else if (op == "binary.+" && std::holds_alternative<std::string>(a) &&
                         std::holds_alternative<std::string>(b))
                    value = std::get<std::string>(a) + std::get<std::string>(b);
                else if (is_number(a) && is_number(b)) {
                    const double x = as_double(a), y = as_double(b);
                    const bool integers = std::holds_alternative<std::int64_t>(a) &&
                                          std::holds_alternative<std::int64_t>(b);
                    if (op == "binary.+") {
                        if (integers) {
                            std::int64_t result = 0;
                            if (!checked_add(std::get<std::int64_t>(a), std::get<std::int64_t>(b), result))
                                report(fn, ins, "Integer overflow in addition");
                            else value = result;
                        } else value = x + y;
                    } else if (op == "binary.-") {
                        if (integers) {
                            std::int64_t result = 0;
                            if (!checked_subtract(std::get<std::int64_t>(a), std::get<std::int64_t>(b), result))
                                report(fn, ins, "Integer overflow in subtraction");
                            else value = result;
                        } else value = x - y;
                    } else if (op == "binary.*") {
                        if (integers) {
                            std::int64_t result = 0;
                            if (!checked_multiply(std::get<std::int64_t>(a), std::get<std::int64_t>(b), result))
                                report(fn, ins, "Integer overflow in multiplication");
                            else value = result;
                        } else value = x * y;
                    }
                    else if (op == "binary./") {
                        if (y == 0.0) report(fn, ins, "Division by zero"); else value = x / y;
                    } else if (op == "binary.%") {
                        if (y == 0.0) report(fn, ins, "Modulo by zero");
                        else value = static_cast<std::int64_t>(std::fmod(x, y));
                    } else if (op == "binary.<") value = x < y;
                    else if (op == "binary.<=") value = x <= y;
                    else if (op == "binary.>") value = x > y;
                    else if (op == "binary.>=") value = x >= y;
                    else report(fn, ins, "Unsupported binary operator '" + op + "'");
                } else report(fn, ins, "Binary operator '" + op + "' requires compatible operands");
                break;
            }
            case BytecodeOp::Call: {
                if (ins.operands.empty()) { report(fn, ins, "Malformed CALL instruction"); break; }
                std::vector<RuntimeValue> call_args;
                for (std::size_t i = 1; i < ins.operands.size(); ++i)
                    call_args.push_back(resolve(ins.operands[i], locals, fn, ins));
                const auto& target = ins.operands[0];
                if (target == "print") {
                    for (std::size_t i = 0; i < call_args.size(); ++i) {
                        if (i) output_ << ' ';
                        output_ << format_runtime_value(call_args[i]);
                    }
                    output_ << '\n';
                } else {
                    const auto found = functions_.find(target);
                    if (found == functions_.end()) report(fn, ins, "Unknown function '" + target + "'");
                    else value = call(*found->second, call_args, depth + 1);
                }
                break;
            }
            case BytecodeOp::Parameter: break;
            case BytecodeOp::Jump:
            case BytecodeOp::JumpIfFalse: {
                const std::size_t target_index = ins.opcode == BytecodeOp::Jump ? 0 : 1;
                if (ins.operands.size() <= target_index) {
                    report(fn, ins, "Malformed branch instruction"); break;
                }
                std::size_t target = 0;
                try {
                    std::size_t used = 0;
                    target = static_cast<std::size_t>(std::stoull(ins.operands[target_index], &used));
                    if (used != ins.operands[target_index].size() || target > fn.code.size())
                        throw std::invalid_argument("invalid jump target");
                } catch (...) {
                    report(fn, ins, "Invalid branch target"); break;
                }
                bool take = true;
                if (ins.opcode == BytecodeOp::JumpIfFalse) take = !truthy(operand(0));
                if (take) pc = target == 0 ? static_cast<std::size_t>(-1) : target - 1;
                break;
            }
            case BytecodeOp::Return:
                if (!ins.operands.empty()) return resolve(ins.operands[0], locals, fn, ins);
                return {};
            case BytecodeOp::LoadMember: case BytecodeOp::StoreMember:
            case BytecodeOp::LoadIndex: case BytecodeOp::StoreIndex:
                report(fn, ins, "Member and index operations are not supported by this VM version");
                break;
            }
            if (!ins.result.empty()) {
                if (!locals.contains(ins.result) && locals.size() >= values_per_frame_limit_)
                    report(fn, ins, "Runtime value limit exceeded in function frame");
                else locals[ins.result] = value;
            }
            if (failed_) return {};
        }
        return {};
    }
};
}
std::string format_runtime_value(const RuntimeValue& value) {
    if (std::holds_alternative<std::monostate>(value)) return "null";
    if (const auto* i = std::get_if<std::int64_t>(&value)) return std::to_string(*i);
    if (const auto* d = std::get_if<double>(&value)) {
        std::ostringstream out; out << std::setprecision(15) << *d; return out.str();
    }
    if (const auto* b = std::get_if<bool>(&value)) return *b ? "true" : "false";
    return std::get<std::string>(value);
}
VirtualMachine::VirtualMachine(std::size_t instruction_limit, std::size_t recursion_limit,
                               std::size_t values_per_frame_limit)
    : instruction_limit_(instruction_limit), recursion_limit_(recursion_limit),
      values_per_frame_limit_(values_per_frame_limit) {}
VMResult VirtualMachine::execute(const BytecodeProgram& program, std::ostream& output) const {
    return Executor(program, output, instruction_limit_, recursion_limit_, values_per_frame_limit_).run();
}
}
