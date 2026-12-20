#include "nexa/semantic.hpp"
#include <algorithm>
#include <utility>

namespace nexa {
namespace {
bool is_numeric(const std::string& type) { return type == "Int" || type == "Float"; }
bool compatible(const std::string& expected, const std::string& actual) {
    return expected == "Any" || actual == "Any" || expected == actual ||
           (expected == "Float" && actual == "Int") || actual == "Null";
}
}
void SemanticAnalyzer::push_scope() { scopes_.emplace_back(); }
void SemanticAnalyzer::pop_scope() { if (!scopes_.empty()) scopes_.pop_back(); }
bool SemanticAnalyzer::declare(const std::string& name, Symbol symbol, const AstNode& node) {
    auto& scope = scopes_.back();
    if (scope.contains(name)) {
        report(node, "Duplicate declaration of '" + name + "' in this scope.");
        return false;
    }
    scope.emplace(name, std::move(symbol));
    return true;
}
SemanticAnalyzer::Symbol* SemanticAnalyzer::lookup(const std::string& name) {
    for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it) {
        const auto found = it->find(name);
        if (found != it->end()) return &found->second;
    }
    return nullptr;
}
bool SemanticAnalyzer::known_type(const std::string& type) const {
    if (type == "Any" || type == "Void" || type == "Int" || type == "Float" ||
        type == "Number" || type == "String" || type == "Bool" || type == "Boolean") return true;
    for (const auto& scope : scopes_) if (scope.contains(type)) return true;
    return false;
}
void SemanticAnalyzer::report(const AstNode& node, const std::string& message) {
    result_.errors.push_back({node.line, node.column, message});
}
SemanticResult SemanticAnalyzer::analyze(const std::vector<AstNode>& declarations) {
    result_ = {};
    scopes_.clear();
    loop_depth_ = 0;
    in_function_ = false;
    current_return_type_ = "Void";
    push_scope();
    // Register type names first so declarations can refer to types declared later.
    for (const auto& node : declarations) {
        if (node.kind == NodeKind::ClassDeclaration || node.kind == NodeKind::ObjectDeclaration)
            declare(node.value, Symbol{node.value, false, false, {}, node.value}, node);
    }
    for (const auto& node : declarations) analyze_node(node);
    pop_scope();
    return std::move(result_);
}
void SemanticAnalyzer::analyze_block(const AstNode& node, bool create_scope) {
    if (create_scope) push_scope();
    for (const auto& child : node.children) analyze_node(child);
    if (create_scope) pop_scope();
}
void SemanticAnalyzer::analyze_node(const AstNode& node) {
    switch (node.kind) {
    case NodeKind::VariableDeclaration: {
        if (node.children.empty()) return;
        const auto& name = node.children[0];
        std::string declared_type = "Any";
        std::size_t initializer_index = node.children.size();
        if (node.children.size() > 1 && node.children[1].kind == NodeKind::TypeReference) {
            declared_type = node.children[1].value;
            if (!known_type(declared_type)) report(node.children[1], "Unknown type '" + declared_type + "'.");
            if (node.children.size() > 2) initializer_index = 2;
        } else if (node.children.size() > 1) initializer_index = 1;
        if (initializer_index == node.children.size() && node.value == "let")
            report(node, "'let' declarations require an initializer.");
        if (initializer_index == node.children.size() && declared_type == "Any")
            report(node, "A variable without an initializer must declare an explicit type.");
        if (initializer_index < node.children.size()) {
            const auto actual = infer(node.children[initializer_index]);
            if (declared_type != "Any" && !compatible(declared_type, actual))
                report(node.children[initializer_index], "Cannot initialize '" + name.value +
                       "' of type " + declared_type + " with " + actual + ".");
            if (declared_type == "Any") declared_type = actual;
        }
        declare(name.value, Symbol{declared_type, node.value == "var", false, {}, "Void"}, name);
        return;
    }
    case NodeKind::FunctionDeclaration: {
        std::vector<std::string> parameter_types;
        std::vector<const AstNode*> parameters;
        std::string return_type = "Void";
        const AstNode* body = nullptr;
        for (const auto& child : node.children) {
            if (child.kind == NodeKind::Parameter) {
                parameters.push_back(&child);
                parameter_types.push_back(child.children.empty() ? "Any" : child.children[0].value);
            } else if (child.kind == NodeKind::TypeReference) return_type = child.value;
            else if (child.kind == NodeKind::Block) body = &child;
        }
        if (!known_type(return_type)) report(node, "Unknown return type '" + return_type + "'.");
        for (const auto& parameter : parameters)
            if (!parameter->children.empty() && !known_type(parameter->children[0].value))
                report(parameter->children[0], "Unknown parameter type '" + parameter->children[0].value + "'.");
        declare(node.value, Symbol{"Function", false, true, parameter_types, return_type}, node);
        const auto enclosing_loop_depth = loop_depth_;
        const auto enclosing_in_function = in_function_;
        const auto enclosing_return_type = current_return_type_;
        loop_depth_ = 0;
        in_function_ = true;
        current_return_type_ = return_type;
        push_scope();
        for (std::size_t i = 0; i < parameters.size(); ++i) {
            const auto& parameter = *parameters[i];
            declare(parameter.value, Symbol{parameter_types[i], false, false, {}, "Void"}, parameter);
        }
        if (body) analyze_block(*body, false);
        pop_scope();
        loop_depth_ = enclosing_loop_depth;
        in_function_ = enclosing_in_function;
        current_return_type_ = enclosing_return_type;
        return;
    }
    case NodeKind::ClassDeclaration:
    case NodeKind::ObjectDeclaration: {
        if (!node.children.empty()) {
            push_scope();
            analyze_block(node.children[0], false);
            pop_scope();
        }
        return;
    }
    case NodeKind::Block: analyze_block(node); return;
    case NodeKind::IfStatement:
        if (!node.children.empty()) {
            const auto condition = infer(node.children[0]);
            if (condition != "Bool" && condition != "Any")
                report(node.children[0], "An if condition must be Bool, got " + condition + ".");
        }
        for (std::size_t i = 1; i < node.children.size(); ++i) analyze_node(node.children[i]);
        return;
    case NodeKind::WhileStatement:
        if (!node.children.empty()) {
            const auto condition = infer(node.children[0]);
            if (condition != "Bool" && condition != "Any")
                report(node.children[0], "A while condition must be Bool, got " + condition + ".");
        }
        ++loop_depth_;
        if (node.children.size() > 1) analyze_node(node.children[1]);
        --loop_depth_;
        return;
    case NodeKind::ForStatement:
        push_scope();
        if (!node.children.empty()) analyze_node(node.children[0]);
        if (node.children.size() > 1) {
            const auto condition = infer(node.children[1]);
            if (condition != "Bool" && condition != "Any")
                report(node.children[1], "A for condition must be Bool, got " + condition + ".");
        }
        if (node.children.size() > 2) analyze_node(node.children[2]);
        ++loop_depth_;
        if (node.children.size() > 3) analyze_node(node.children[3]);
        --loop_depth_;
        pop_scope();
        return;
    case NodeKind::BreakStatement:
    case NodeKind::ContinueStatement:
        if (loop_depth_ == 0)
            report(node, "'" + node.value + "' can only be used inside a loop.");
        return;
    case NodeKind::ReturnStatement:
        if (!in_function_) {
            report(node, "'return' can only be used inside a function.");
            return;
        }
        if (node.children.empty()) {
            if (current_return_type_ != "Void")
                report(node, "A function returning " + current_return_type_ + " must return a value.");
        } else {
            const auto actual = infer(node.children[0]);
            if (current_return_type_ == "Void")
                report(node, "A Void function cannot return a value.");
            else if (!compatible(current_return_type_, actual))
                report(node.children[0], "Return type mismatch: expected " + current_return_type_ + ", got " + actual + ".");
        }
        return;
    case NodeKind::ExpressionStatement:
        if (!node.children.empty()) (void)infer(node.children[0]);
        return;
    default: (void)infer(node); return;
    }
}
std::string SemanticAnalyzer::infer(const AstNode& node) {
    switch (node.kind) {
    case NodeKind::NumberLiteral:
        return node.value.find('.') == std::string::npos ? "Int" : "Float";
    case NodeKind::StringLiteral: return "String";
    case NodeKind::BooleanLiteral: return "Bool";
    case NodeKind::NullLiteral: return "Null";
    case NodeKind::GroupingExpression:
        return node.children.empty() ? "Any" : infer(node.children[0]);
    case NodeKind::Identifier: {
        auto* symbol = lookup(node.value);
        if (!symbol) {
            if (node.value == "print") return "BuiltinFunction";
            report(node, "Undefined identifier '" + node.value + "'.");
            return "Any";
        }
        return symbol->function ? "Function" : symbol->type;
    }
    case NodeKind::UnaryExpression: {
        if (node.children.empty()) return "Any";
        const auto operand = infer(node.children[0]);
        if (node.value == "!") {
            if (operand != "Bool" && operand != "Any")
                report(node, "Logical operator '!' requires a Bool operand, got " + operand + ".");
            return "Bool";
        }
        if (!is_numeric(operand) && operand != "Any")
            report(node, "Unary operator '" + node.value + "' requires a numeric operand, got " + operand + ".");
        return operand;
    }
    case NodeKind::BinaryExpression: {
        if (node.children.size() < 2) return "Any";
        const auto left = infer(node.children[0]);
        const auto right = infer(node.children[1]);
        if (node.value == "&&" || node.value == "||") {
            if ((left != "Bool" && left != "Any") || (right != "Bool" && right != "Any"))
                report(node, "Logical operator '" + node.value + "' requires Bool operands, got " + left + " and " + right + ".");
            return "Bool";
        }
        if (node.value == "==" || node.value == "!=" || node.value == "<" ||
            node.value == "<=" || node.value == ">" || node.value == ">=") return "Bool";
        if (node.value == "+" && left == "String" && right == "String") return "String";
        if (is_numeric(left) && is_numeric(right))
            return left == "Float" || right == "Float" ? "Float" : "Int";
        report(node, "Operator '" + node.value + "' is not defined for " + left + " and " + right + ".");
        return "Any";
    }
    case NodeKind::AssignmentExpression: {
        if (node.children.size() < 2) return "Any";
        const auto& target = node.children[0];
        const auto actual = infer(node.children[1]);
        if (target.kind == NodeKind::Identifier) {
            auto* symbol = lookup(target.value);
            if (!symbol) report(target, "Cannot assign to undefined identifier '" + target.value + "'.");
            else {
                if (!symbol->mutable_value) report(target, "Cannot assign to immutable 'let' value '" + target.value + "'.");
                if (!compatible(symbol->type, actual))
                    report(node, "Cannot assign " + actual + " to " + symbol->type + " variable '" + target.value + "'.");
            }
        } else {
            (void)infer(target);
        }
        return actual;
    }
    case NodeKind::CallExpression: {
        if (node.children.empty()) return "Any";
        const auto& callee = node.children[0];
        if (callee.kind == NodeKind::Identifier && callee.value == "print") {
            for (std::size_t i = 1; i < node.children.size(); ++i) (void)infer(node.children[i]);
            return "Void";
        }
        Symbol* function = nullptr;
        if (callee.kind == NodeKind::Identifier) function = lookup(callee.value);
        if (!function) {
            (void)infer(callee);
            for (std::size_t i = 1; i < node.children.size(); ++i) (void)infer(node.children[i]);
            return "Any";
        }
        if (!function->function) report(callee, "'" + callee.value + "' is not callable.");
        else {
            const auto count = node.children.size() - 1;
            if (count != function->parameter_types.size())
                report(node, "Function '" + callee.value + "' expects " +
                       std::to_string(function->parameter_types.size()) + " argument(s), got " +
                       std::to_string(count) + ".");
            const auto checked = std::min(count, function->parameter_types.size());
            for (std::size_t i = 0; i < count; ++i) {
                const auto actual = infer(node.children[i + 1]);
                if (i < checked && !compatible(function->parameter_types[i], actual))
                    report(node.children[i + 1], "Argument " + std::to_string(i + 1) +
                           " of '" + callee.value + "' expects " + function->parameter_types[i] +
                           ", got " + actual + ".");
            }
            return function->return_type;
        }
        return "Any";
    }
    case NodeKind::MemberExpression:
        if (!node.children.empty()) (void)infer(node.children[0]);
        return "Any";
    case NodeKind::IndexExpression:
        for (const auto& child : node.children) (void)infer(child);
        return "Any";
    case NodeKind::VariableDeclaration:
    case NodeKind::FunctionDeclaration:
    case NodeKind::ClassDeclaration:
    case NodeKind::ObjectDeclaration:
    case NodeKind::Parameter:
    case NodeKind::Block:
    case NodeKind::ExpressionStatement:
    case NodeKind::TypeReference:
    case NodeKind::IfStatement:
    case NodeKind::WhileStatement:
    case NodeKind::ForStatement:
    case NodeKind::BreakStatement:
    case NodeKind::ContinueStatement:
    case NodeKind::ReturnStatement: return "Void";
    }
    return "Any";
}
}
