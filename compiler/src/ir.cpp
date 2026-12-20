#include "nexa/ir.hpp"
#include <sstream>
#include <utility>
#include <unordered_map>
namespace nexa {
namespace {
class Lowering {
public:
    IRModule run(const std::vector<AstNode>& declarations) {
        module_.functions.push_back(IRFunction{"__module_init", {}, "Void", {}});
        current_index_ = 0;
        scopes_.emplace_back();
        for (const auto& node : declarations) {
            if (node.kind == NodeKind::FunctionDeclaration) lower_function(node);
            else if (node.kind == NodeKind::ClassDeclaration || node.kind == NodeKind::ObjectDeclaration)
                module_.types.push_back({node.value, node.kind == NodeKind::ClassDeclaration});
            else lower_statement(node);
        }
        emit("ret", {}, {}, 1, 1);
        return std::move(module_);
    }
private:
    IRModule module_;
    std::size_t current_index_{0};
    std::size_t next_temp_{0};
    struct LoopContext { std::vector<std::size_t> breaks; std::vector<std::size_t> continues; };
    std::vector<LoopContext> loops_;
    std::vector<std::unordered_map<std::string, std::string>> scopes_;
    std::size_t next_local_{0};
    std::string bind_variable(const std::string& name, bool global = false) {
        const auto internal = global ? name : "__nexa_local_" + std::to_string(next_local_++) + "_" + name;
        scopes_.back()[name] = internal;
        return internal;
    }
    std::string resolve_variable(const std::string& name) const {
        for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it) {
            const auto found = it->find(name);
            if (found != it->end()) return found->second;
        }
        return name;
    }
    std::string temp() { return "%t" + std::to_string(next_temp_++); }
    void emit(std::string opcode, std::string result, std::vector<std::string> operands,
              std::size_t line, std::size_t column) {
        module_.functions.at(current_index_).instructions.push_back(
            {std::move(opcode), std::move(result), std::move(operands), line, column});
    }
    std::string emit_value(const std::string& opcode, const std::string& value, const AstNode& node) {
        const auto result = temp();
        emit(opcode, result, {value}, node.line, node.column);
        return result;
    }
    std::string lower_expression(const AstNode& node) {
        switch (node.kind) {
        case NodeKind::NumberLiteral:
            return emit_value(node.value.find('.') == std::string::npos ? "const.int" : "const.float", node.value, node);
        case NodeKind::StringLiteral: return emit_value("const.string", node.value, node);
        case NodeKind::BooleanLiteral: return emit_value("const.bool", node.value, node);
        case NodeKind::NullLiteral: return emit_value("const.null", "null", node);
        case NodeKind::Identifier: {
            const auto result = temp();
            emit("load", result, {resolve_variable(node.value)}, node.line, node.column);
            return result;
        }
        case NodeKind::GroupingExpression:
            return node.children.empty() ? "undef" : lower_expression(node.children[0]);
        case NodeKind::UnaryExpression: {
            if (node.children.empty()) return "undef";
            const auto operand = lower_expression(node.children[0]);
            const auto result = temp();
            emit("unary." + node.value, result, {operand}, node.line, node.column);
            return result;
        }
        case NodeKind::BinaryExpression: {
            if (node.children.size() < 2) return "undef";
            const auto left = lower_expression(node.children[0]);
            if (node.value == "&&" || node.value == "||") {
                const auto result = temp();
                const bool is_and = node.value == "&&";
                const auto short_branch = module_.functions.at(current_index_).instructions.size();
                emit("jump.if.false", {}, {left, "0"}, node.line, node.column);
                if (!is_and) {
                    emit("const.bool", result, {"true"}, node.line, node.column);
                    const auto finish = module_.functions.at(current_index_).instructions.size();
                    emit("jump", {}, {"0"}, node.line, node.column);
                    auto& code = module_.functions.at(current_index_).instructions;
                    code[short_branch].operands[1] = std::to_string(code.size());
                    const auto right = lower_expression(node.children[1]);
                    const auto right_false = code.size();
                    emit("jump.if.false", {}, {right, "0"}, node.line, node.column);
                    emit("const.bool", result, {"true"}, node.line, node.column);
                    const auto right_finish = code.size();
                    emit("jump", {}, {"0"}, node.line, node.column);
                    const auto false_label = code.size();
                    emit("const.bool", result, {"false"}, node.line, node.column);
                    const auto end = module_.functions.at(current_index_).instructions.size();
                    auto& patched = module_.functions.at(current_index_).instructions;
                    patched[right_false].operands[1] = std::to_string(false_label);
                    patched[right_finish].operands[0] = std::to_string(end);
                    patched[finish].operands[0] = std::to_string(end);
                    return result;
                }
                const auto right = lower_expression(node.children[1]);
                const auto right_false = module_.functions.at(current_index_).instructions.size();
                emit("jump.if.false", {}, {right, "0"}, node.line, node.column);
                emit("const.bool", result, {"true"}, node.line, node.column);
                const auto finish = module_.functions.at(current_index_).instructions.size();
                emit("jump", {}, {"0"}, node.line, node.column);
                const auto false_label = module_.functions.at(current_index_).instructions.size();
                emit("const.bool", result, {"false"}, node.line, node.column);
                const auto end = module_.functions.at(current_index_).instructions.size();
                auto& code = module_.functions.at(current_index_).instructions;
                code[short_branch].operands[1] = std::to_string(false_label);
                code[right_false].operands[1] = std::to_string(false_label);
                code[finish].operands[0] = std::to_string(end);
                return result;
            }
            const auto right = lower_expression(node.children[1]);
            const auto result = temp();
            emit("binary." + node.value, result, {left, right}, node.line, node.column);
            return result;
        }
        case NodeKind::AssignmentExpression: {
            if (node.children.size() < 2) return "undef";
            const auto& target = node.children[0];
            const auto value = lower_expression(node.children[1]);
            if (target.kind == NodeKind::Identifier)
                emit("store", {}, {resolve_variable(target.value), value}, node.line, node.column);
            else if (target.kind == NodeKind::MemberExpression && !target.children.empty()) {
                const auto object = lower_expression(target.children[0]);
                emit("store.member", {}, {object, target.value, value}, node.line, node.column);
            } else if (target.kind == NodeKind::IndexExpression && target.children.size() == 2) {
                const auto object = lower_expression(target.children[0]);
                const auto index = lower_expression(target.children[1]);
                emit("store.index", {}, {object, index, value}, node.line, node.column);
            }
            return value;
        }
        case NodeKind::CallExpression: {
            if (node.children.empty()) return "undef";
            std::vector<std::string> operands;
            const auto& callee = node.children[0];
            operands.push_back(callee.kind == NodeKind::Identifier ? callee.value : lower_expression(callee));
            for (std::size_t i = 1; i < node.children.size(); ++i)
                operands.push_back(lower_expression(node.children[i]));
            const auto result = temp();
            emit("call", result, std::move(operands), node.line, node.column);
            return result;
        }
        case NodeKind::MemberExpression: {
            if (node.children.empty()) return "undef";
            const auto object = lower_expression(node.children[0]);
            const auto result = temp();
            emit("load.member", result, {object, node.value}, node.line, node.column);
            return result;
        }
        case NodeKind::IndexExpression: {
            if (node.children.size() < 2) return "undef";
            const auto object = lower_expression(node.children[0]);
            const auto index = lower_expression(node.children[1]);
            const auto result = temp();
            emit("load.index", result, {object, index}, node.line, node.column);
            return result;
        }
        default: return "undef";
        }
    }
    void lower_statement(const AstNode& node) {
        switch (node.kind) {
        case NodeKind::VariableDeclaration: {
            if (node.children.empty()) return;
            std::string value = "undef";
            std::size_t initializer = 1;
            if (node.children.size() > 1 && node.children[1].kind == NodeKind::TypeReference) initializer = 2;
            if (initializer < node.children.size()) value = lower_expression(node.children[initializer]);
            const bool global = current_index_ == 0 && scopes_.size() == 1;
            const auto storage_name = bind_variable(node.children[0].value, global);
            emit("declare", {}, {node.value, storage_name, value}, node.line, node.column);
            return;
        }
        case NodeKind::ExpressionStatement:
            if (!node.children.empty()) (void)lower_expression(node.children[0]);
            return;
        case NodeKind::Block:
            scopes_.emplace_back();
            for (const auto& child : node.children) lower_statement(child);
            scopes_.pop_back();
            return;
        case NodeKind::IfStatement: {
            if (node.children.size() < 2) return;
            const auto condition = lower_expression(node.children[0]);
            const auto branch = module_.functions.at(current_index_).instructions.size();
            emit("jump.if.false", {}, {condition, "0"}, node.line, node.column);
            lower_statement(node.children[1]);
            if (node.children.size() > 2) {
                const auto finish = module_.functions.at(current_index_).instructions.size();
                emit("jump", {}, {"0"}, node.line, node.column);
                auto& instructions = module_.functions.at(current_index_).instructions;
                instructions[branch].operands[1] = std::to_string(instructions.size());
                lower_statement(node.children[2]);
                instructions[finish].operands[0] = std::to_string(instructions.size());
            } else {
                auto& instructions = module_.functions.at(current_index_).instructions;
                instructions[branch].operands[1] = std::to_string(instructions.size());
            }
            return;
        }
        case NodeKind::WhileStatement: {
            if (node.children.size() < 2) return;
            const auto loop_start = module_.functions.at(current_index_).instructions.size();
            const auto condition = lower_expression(node.children[0]);
            const auto exit_jump = module_.functions.at(current_index_).instructions.size();
            emit("jump.if.false", {}, {condition, "0"}, node.line, node.column);
            loops_.emplace_back();
            lower_statement(node.children[1]);
            emit("jump", {}, {std::to_string(loop_start)}, node.line, node.column);
            const auto loop_end = module_.functions.at(current_index_).instructions.size();
            auto& instructions = module_.functions.at(current_index_).instructions;
            instructions[exit_jump].operands[1] = std::to_string(loop_end);
            const auto context = std::move(loops_.back());
            loops_.pop_back();
            for (const auto jump : context.breaks) instructions[jump].operands[0] = std::to_string(loop_end);
            for (const auto jump : context.continues) instructions[jump].operands[0] = std::to_string(loop_start);
            return;
        }
        case NodeKind::ForStatement: {
            if (node.children.size() < 4) return;
            scopes_.emplace_back();
            lower_statement(node.children[0]);
            const auto loop_start = module_.functions.at(current_index_).instructions.size();
            const auto condition = lower_expression(node.children[1]);
            const auto exit_jump = module_.functions.at(current_index_).instructions.size();
            emit("jump.if.false", {}, {condition, "0"}, node.line, node.column);
            loops_.emplace_back();
            lower_statement(node.children[3]);
            const auto increment_start = module_.functions.at(current_index_).instructions.size();
            lower_statement(node.children[2]);
            emit("jump", {}, {std::to_string(loop_start)}, node.line, node.column);
            const auto loop_end = module_.functions.at(current_index_).instructions.size();
            auto& instructions = module_.functions.at(current_index_).instructions;
            instructions[exit_jump].operands[1] = std::to_string(loop_end);
            const auto context = std::move(loops_.back());
            loops_.pop_back();
            for (const auto jump : context.breaks) instructions[jump].operands[0] = std::to_string(loop_end);
            for (const auto jump : context.continues) instructions[jump].operands[0] = std::to_string(increment_start);
            scopes_.pop_back();
            return;
        }
        case NodeKind::ReturnStatement: {
            if (node.children.empty()) emit("ret", {}, {}, node.line, node.column);
            else {
                const auto value = lower_expression(node.children[0]);
                emit("ret", {}, {value}, node.line, node.column);
            }
            return;
        }
        case NodeKind::BreakStatement:
        case NodeKind::ContinueStatement: {
            if (loops_.empty()) return;
            const auto jump = module_.functions.at(current_index_).instructions.size();
            emit("jump", {}, {"0"}, node.line, node.column);
            if (node.kind == NodeKind::BreakStatement) loops_.back().breaks.push_back(jump);
            else loops_.back().continues.push_back(jump);
            return;
        }
        case NodeKind::FunctionDeclaration: case NodeKind::ClassDeclaration: case NodeKind::ObjectDeclaration:
            return;
        default: (void)lower_expression(node); return;
        }
    }
    void lower_function(const AstNode& node) {
        IRFunction function;
        function.name = node.value;
        const AstNode* body = nullptr;
        for (const auto& child : node.children) {
            if (child.kind == NodeKind::Parameter) function.parameters.push_back(child.value);
            else if (child.kind == NodeKind::TypeReference) function.return_type = child.value;
            else if (child.kind == NodeKind::Block) body = &child;
        }
        module_.functions.push_back(std::move(function));
        current_index_ = module_.functions.size() - 1;
        scopes_.emplace_back();
        for (std::size_t i = 0; i < module_.functions[current_index_].parameters.size(); ++i) {
            const auto parameter = module_.functions[current_index_].parameters[i];
            const auto storage_name = bind_variable(parameter);
            module_.functions[current_index_].parameters[i] = storage_name;
            emit("parameter", {}, {storage_name}, node.line, node.column);
        }
        bool returned_expression = false;
        if (body) {
            for (std::size_t i = 0; i < body->children.size(); ++i) {
                const auto& statement = body->children[i];
                if (i + 1 == body->children.size() &&
                    statement.kind == NodeKind::ExpressionStatement && !statement.children.empty()) {
                    const auto value = lower_expression(statement.children[0]);
                    emit("ret", {}, {value}, statement.line, statement.column);
                    returned_expression = true;
                } else lower_statement(statement);
            }
        }
        if (!returned_expression) emit("ret", {}, {}, node.line, node.column);
        scopes_.pop_back();
        current_index_ = 0;
    }
};
}
IRModule IRLowerer::lower(const std::vector<AstNode>& declarations) {
    return Lowering{}.run(declarations);
}
std::string format_ir(const IRModule& module) {
    std::ostringstream out;
    out << "module " << module.name << '\n';
    for (const auto& type : module.types)
        out << (type.is_class ? "class " : "object ") << type.name << '\n';
    for (const auto& function : module.functions) {
        out << "\nfunc @" << function.name << '(';
        for (std::size_t i = 0; i < function.parameters.size(); ++i) {
            if (i) out << ", ";
            out << '%' << function.parameters[i];
        }
        out << ") -> " << function.return_type << " {\n";
        for (const auto& instruction : function.instructions) {
            out << "  ";
            if (!instruction.result.empty()) out << instruction.result << " = ";
            out << instruction.opcode;
            for (const auto& operand : instruction.operands) out << ' ' << operand;
            out << "  ; " << instruction.line << ':' << instruction.column << '\n';
        }
        out << "}\n";
    }
    return out.str();
}
}
