#pragma once
#include "nexa/parser.hpp"
#include <string>
#include <unordered_map>
#include <vector>

namespace nexa {
struct SemanticError {
    std::size_t line{1};
    std::size_t column{1};
    std::string message;
};
struct SemanticResult {
    std::vector<SemanticError> errors;
    [[nodiscard]] bool success() const { return errors.empty(); }
};
class SemanticAnalyzer {
public:
    [[nodiscard]] SemanticResult analyze(const std::vector<AstNode>& declarations);
private:
    struct Symbol {
        std::string type{"Any"};
        bool mutable_value{false};
        bool function{false};
        std::vector<std::string> parameter_types;
        std::string return_type{"Void"};
    };
    std::vector<std::unordered_map<std::string, Symbol>> scopes_;
    SemanticResult result_;
    std::size_t loop_depth_{0};
    bool in_function_{false};
    std::string current_return_type_{"Void"};
    void push_scope();
    void pop_scope();
    bool declare(const std::string& name, Symbol symbol, const AstNode& node);
    [[nodiscard]] Symbol* lookup(const std::string& name);
    [[nodiscard]] bool known_type(const std::string& type) const;
    void analyze_node(const AstNode& node);
    void analyze_block(const AstNode& node, bool create_scope = true);
    [[nodiscard]] std::string infer(const AstNode& node);
    void report(const AstNode& node, const std::string& message);
};
}
