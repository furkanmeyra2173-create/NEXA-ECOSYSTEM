#pragma once
#include "nexa/lexer.hpp"
#include <string>
#include <vector>

namespace nexa {
enum class NodeKind {
    VariableDeclaration, FunctionDeclaration, ClassDeclaration, ObjectDeclaration, IfStatement, WhileStatement, ForStatement, BreakStatement, ContinueStatement, ReturnStatement,
    Parameter, Block, ExpressionStatement, Identifier, TypeReference, NumberLiteral, StringLiteral,
    BooleanLiteral, NullLiteral, UnaryExpression, BinaryExpression, AssignmentExpression,
    CallExpression, MemberExpression, IndexExpression, GroupingExpression
};

struct AstNode {
    NodeKind kind;
    std::string value;
    std::size_t line{1};
    std::size_t column{1};
    std::vector<AstNode> children;
};

struct ParseError {
    std::size_t line{1};
    std::size_t column{1};
    std::string message;
};

struct ParseResult {
    std::vector<AstNode> declarations;
    std::vector<ParseError> errors;
    [[nodiscard]] bool success() const { return errors.empty(); }
};

class Parser {
public:
    explicit Parser(std::vector<Token> tokens);
    [[nodiscard]] ParseResult parse();
private:
    std::vector<Token> tokens_;
    std::size_t current_{0};
    ParseResult result_;

    [[nodiscard]] const Token& peek() const;
    [[nodiscard]] const Token& previous() const;
    [[nodiscard]] bool is_at_end() const;
    const Token& advance();
    bool check(TokenKind kind) const;
    bool match(TokenKind kind);
    bool match_any(std::initializer_list<TokenKind> kinds);
    const Token& consume(TokenKind kind, const std::string& message);
    void report(const Token& token, const std::string& message);
    void synchronize();

    AstNode declaration();
    AstNode statement();
    AstNode if_statement();
    AstNode while_statement();
    AstNode for_statement();
    AstNode variable_declaration();
    AstNode function_declaration();
    AstNode type_declaration(bool is_class);
    AstNode block();
    AstNode expression_statement();
    AstNode parameter();
    AstNode expression();
    AstNode assignment();
    AstNode binary_expression(int minimum_precedence);
    AstNode unary();
    AstNode postfix();
    AstNode primary();
    static int precedence(TokenKind kind);
};
[[nodiscard]] std::string_view node_kind_name(NodeKind kind);
}
