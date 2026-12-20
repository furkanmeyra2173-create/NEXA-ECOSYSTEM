#include "nexa/parser.hpp"
#include <initializer_list>
#include <utility>

namespace nexa {
Parser::Parser(std::vector<Token> tokens) : tokens_(std::move(tokens)) {
    if (tokens_.empty() || tokens_.back().kind != TokenKind::EndOfFile)
        tokens_.push_back({TokenKind::EndOfFile, "", 1, 1});
}

const Token& Parser::peek() const { return tokens_[current_]; }
const Token& Parser::previous() const { return tokens_[current_ - 1]; }
bool Parser::is_at_end() const { return peek().kind == TokenKind::EndOfFile; }
const Token& Parser::advance() { if (!is_at_end()) ++current_; return previous(); }
bool Parser::check(TokenKind kind) const { return peek().kind == kind; }
bool Parser::match(TokenKind kind) { if (!check(kind)) return false; advance(); return true; }
bool Parser::match_any(std::initializer_list<TokenKind> kinds) {
    for (const auto kind : kinds) if (match(kind)) return true;
    return false;
}
const Token& Parser::consume(TokenKind kind, const std::string& message) {
    if (check(kind)) return advance();
    report(peek(), message);
    throw 0;
}
void Parser::report(const Token& token, const std::string& message) {
    result_.errors.push_back({token.line, token.column, message});
}
void Parser::synchronize() {
    if (!is_at_end()) advance();
    while (!is_at_end()) {
        if (previous().kind == TokenKind::Semicolon || previous().kind == TokenKind::RightBrace) return;
        if (check(TokenKind::Let) || check(TokenKind::Var) || check(TokenKind::Func) ||
            check(TokenKind::Function) || check(TokenKind::Class) || check(TokenKind::Object)) return;
        advance();
    }
}

ParseResult Parser::parse() {
    while (!is_at_end()) {
        const auto before = current_;
        try { result_.declarations.push_back(declaration()); }
        catch (int) { synchronize(); }
        if (current_ == before && !is_at_end()) advance();
    }
    return std::move(result_);
}

AstNode Parser::declaration() {
    if (match_any({TokenKind::Let, TokenKind::Var})) return variable_declaration();
    if (match_any({TokenKind::Func, TokenKind::Function})) return function_declaration();
    if (match(TokenKind::Class)) return type_declaration(true);
    if (match(TokenKind::Object)) return type_declaration(false);
    return statement();
}

AstNode Parser::variable_declaration() {
    const auto keyword = previous();
    const auto& name = consume(TokenKind::Identifier, "Expected a variable name after declaration keyword.");
    AstNode node{NodeKind::VariableDeclaration, keyword.lexeme, keyword.line, keyword.column, {}};
    node.children.push_back({NodeKind::Identifier, name.lexeme, name.line, name.column, {}});
    if (match(TokenKind::Colon)) {
        const auto& type = consume(TokenKind::Identifier, "Expected a type name after ':'.");
        node.children.push_back({NodeKind::TypeReference, type.lexeme, type.line, type.column, {}});
    }
    if (match(TokenKind::Equal)) node.children.push_back(expression());
    match(TokenKind::Semicolon);
    return node;
}

AstNode Parser::parameter() {
    const auto& name = consume(TokenKind::Identifier, "Expected a parameter name.");
    AstNode node{NodeKind::Parameter, name.lexeme, name.line, name.column, {}};
    if (match(TokenKind::Colon)) {
        const auto& type = consume(TokenKind::Identifier, "Expected a parameter type after ':'.");
        node.children.push_back({NodeKind::Identifier, type.lexeme, type.line, type.column, {}});
    }
    return node;
}

AstNode Parser::function_declaration() {
    const auto keyword = previous();
    const auto& name = consume(TokenKind::Identifier, "Expected a function name.");
    AstNode node{NodeKind::FunctionDeclaration, name.lexeme, keyword.line, keyword.column, {}};
    consume(TokenKind::LeftParen, "Expected '(' after function name.");
    if (!check(TokenKind::RightParen)) {
        do { node.children.push_back(parameter()); } while (match(TokenKind::Comma));
    }
    consume(TokenKind::RightParen, "Expected ')' after function parameters.");
    if (match(TokenKind::Arrow)) {
        const auto& return_type = consume(TokenKind::Identifier, "Expected a return type after '->'.");
        node.children.push_back({NodeKind::TypeReference, return_type.lexeme, return_type.line, return_type.column, {}});
    }
    node.children.push_back(block());
    return node;
}

AstNode Parser::type_declaration(bool is_class) {
    const auto keyword = previous();
    const auto& name = consume(TokenKind::Identifier, "Expected a type name.");
    AstNode node{is_class ? NodeKind::ClassDeclaration : NodeKind::ObjectDeclaration,
                 name.lexeme, keyword.line, keyword.column, {}};
    node.children.push_back(block());
    return node;
}

AstNode Parser::block() {
    const auto& opening = consume(TokenKind::LeftBrace, "Expected '{' to begin a block.");
    AstNode node{NodeKind::Block, "{}", opening.line, opening.column, {}};
    while (!check(TokenKind::RightBrace) && !is_at_end()) {
        const auto before = current_;
        try { node.children.push_back(declaration()); }
        catch (int) { synchronize(); }
        if (current_ == before && !is_at_end()) advance();
    }
    consume(TokenKind::RightBrace, "Expected '}' after block contents.");
    return node;
}

AstNode Parser::statement() {
    if (match(TokenKind::If)) return if_statement();
    if (match(TokenKind::While)) return while_statement();
    if (match(TokenKind::For)) return for_statement();
    if (match(TokenKind::Break)) { const auto t = previous(); match(TokenKind::Semicolon); return {NodeKind::BreakStatement, "break", t.line, t.column, {}}; }
    if (match(TokenKind::Continue)) { const auto t = previous(); match(TokenKind::Semicolon); return {NodeKind::ContinueStatement, "continue", t.line, t.column, {}}; }
    if (match(TokenKind::Return)) {
        const auto t = previous();
        std::vector<AstNode> children;
        if (!check(TokenKind::Semicolon) && !check(TokenKind::RightBrace) && !is_at_end()) children.push_back(expression());
        match(TokenKind::Semicolon);
        return {NodeKind::ReturnStatement, "return", t.line, t.column, std::move(children)};
    }
    if (match(TokenKind::LeftBrace)) {
        const auto opening = previous();
        AstNode node{NodeKind::Block, "{}", opening.line, opening.column, {}};
        while (!check(TokenKind::RightBrace) && !is_at_end()) {
            const auto before = current_;
            try { node.children.push_back(declaration()); }
            catch (int) { synchronize(); }
            if (current_ == before && !is_at_end()) advance();
        }
        consume(TokenKind::RightBrace, "Expected '}' after block contents.");
        return node;
    }
    return expression_statement();
}
AstNode Parser::if_statement() {
    const auto keyword = previous();
    consume(TokenKind::LeftParen, "Expected '(' after 'if'.");
    auto condition = expression();
    consume(TokenKind::RightParen, "Expected ')' after if condition.");
    auto then_branch = statement();
    AstNode node{NodeKind::IfStatement, "if", keyword.line, keyword.column, {}};
    node.children.push_back(std::move(condition));
    node.children.push_back(std::move(then_branch));
    if (match(TokenKind::Else)) node.children.push_back(statement());
    return node;
}
AstNode Parser::while_statement() {
    const auto keyword = previous();
    consume(TokenKind::LeftParen, "Expected '(' after 'while'.");
    auto condition = expression();
    consume(TokenKind::RightParen, "Expected ')' after while condition.");
    auto body = statement();
    return {NodeKind::WhileStatement, "while", keyword.line, keyword.column,
            {std::move(condition), std::move(body)}};
}

AstNode Parser::for_statement() {
    const auto keyword = previous();
    consume(TokenKind::LeftParen, "Expected '(' after 'for'.");
    AstNode initializer{NodeKind::Block, "{}", keyword.line, keyword.column, {}};
    if (match(TokenKind::Semicolon)) { }
    else if (match_any({TokenKind::Let, TokenKind::Var})) initializer = variable_declaration();
    else initializer = expression_statement();
    AstNode condition{NodeKind::BooleanLiteral, "true", keyword.line, keyword.column, {}};
    if (!check(TokenKind::Semicolon)) condition = expression();
    consume(TokenKind::Semicolon, "Expected ';' after for-loop condition.");
    AstNode increment{NodeKind::Block, "{}", keyword.line, keyword.column, {}};
    if (!check(TokenKind::RightParen)) {
        auto value = expression();
        increment = {NodeKind::ExpressionStatement, "", value.line, value.column, {std::move(value)}};
    }
    consume(TokenKind::RightParen, "Expected ')' after for-loop clauses.");
    auto body = statement();
    return {NodeKind::ForStatement, "for", keyword.line, keyword.column,
            {std::move(initializer), std::move(condition), std::move(increment), std::move(body)}};
}

AstNode Parser::expression_statement() {
    auto value = expression();
    match(TokenKind::Semicolon);
    return {NodeKind::ExpressionStatement, "", value.line, value.column, {std::move(value)}};
}

AstNode Parser::expression() { return assignment(); }

AstNode Parser::assignment() {
    auto left = binary_expression(1);
    if (match(TokenKind::Equal)) {
        const auto equals = previous();
        auto right = assignment();
        if (left.kind != NodeKind::Identifier && left.kind != NodeKind::MemberExpression &&
            left.kind != NodeKind::IndexExpression)
            report(equals, "Invalid assignment target.");
        return {NodeKind::AssignmentExpression, "=", equals.line, equals.column,
                {std::move(left), std::move(right)}};
    }
    return left;
}

int Parser::precedence(TokenKind kind) {
    switch (kind) {
        case TokenKind::OrOr: return 1;
        case TokenKind::AndAnd: return 2;
        case TokenKind::EqualEqual: case TokenKind::BangEqual: return 3;
        case TokenKind::Less: case TokenKind::LessEqual:
        case TokenKind::Greater: case TokenKind::GreaterEqual: return 4;
        case TokenKind::Plus: case TokenKind::Minus: return 5;
        case TokenKind::Star: case TokenKind::Slash: case TokenKind::Percent: return 6;
        default: return 0;
    }
}

AstNode Parser::binary_expression(int minimum_precedence) {
    auto left = unary();
    while (precedence(peek().kind) >= minimum_precedence) {
        const auto op = advance();
        const int next = precedence(op.kind) + 1;
        auto right = binary_expression(next);
        left = {NodeKind::BinaryExpression, op.lexeme, op.line, op.column,
                {std::move(left), std::move(right)}};
    }
    return left;
}

AstNode Parser::unary() {
    if (match_any({TokenKind::Bang, TokenKind::Minus, TokenKind::Plus})) {
        const auto op = previous();
        return {NodeKind::UnaryExpression, op.lexeme, op.line, op.column, {unary()}};
    }
    return postfix();
}

AstNode Parser::postfix() {
    auto value = primary();
    for (;;) {
        if (match(TokenKind::LeftParen)) {
            const auto open = previous();
            AstNode call{NodeKind::CallExpression, "call", open.line, open.column, {std::move(value)}};
            if (!check(TokenKind::RightParen)) {
                do { call.children.push_back(expression()); } while (match(TokenKind::Comma));
            }
            consume(TokenKind::RightParen, "Expected ')' after call arguments.");
            value = std::move(call);
        } else if (match(TokenKind::Dot)) {
            const auto dot = previous();
            const auto& member = consume(TokenKind::Identifier, "Expected a member name after '.'.");
            value = {NodeKind::MemberExpression, member.lexeme, dot.line, dot.column, {std::move(value)}};
        } else if (match(TokenKind::LeftBracket)) {
            const auto bracket = previous();
            auto index = expression();
            consume(TokenKind::RightBracket, "Expected ']' after index.");
            value = {NodeKind::IndexExpression, "[]", bracket.line, bracket.column,
                     {std::move(value), std::move(index)}};
        } else break;
    }
    return value;
}

AstNode Parser::primary() {
    const auto token = peek();
    if (match(TokenKind::Number)) return {NodeKind::NumberLiteral, token.lexeme, token.line, token.column, {}};
    if (match(TokenKind::String)) return {NodeKind::StringLiteral, token.lexeme, token.line, token.column, {}};
    if (match_any({TokenKind::True, TokenKind::False}))
        return {NodeKind::BooleanLiteral, token.lexeme, token.line, token.column, {}};
    if (match(TokenKind::Null)) return {NodeKind::NullLiteral, token.lexeme, token.line, token.column, {}};
    if (match(TokenKind::Identifier)) return {NodeKind::Identifier, token.lexeme, token.line, token.column, {}};
    if (match(TokenKind::LeftParen)) {
        auto inner = expression();
        consume(TokenKind::RightParen, "Expected ')' after expression.");
        return {NodeKind::GroupingExpression, "()", token.line, token.column, {std::move(inner)}};
    }
    report(token, "Expected an expression.");
    throw 0;
}

std::string_view node_kind_name(NodeKind kind) {
    switch (kind) {
        case NodeKind::VariableDeclaration: return "VariableDeclaration";
        case NodeKind::FunctionDeclaration: return "FunctionDeclaration";
        case NodeKind::ClassDeclaration: return "ClassDeclaration";
        case NodeKind::ObjectDeclaration: return "ObjectDeclaration";
        case NodeKind::IfStatement: return "IfStatement";
        case NodeKind::WhileStatement: return "WhileStatement";
        case NodeKind::ForStatement: return "ForStatement";
        case NodeKind::BreakStatement: return "BreakStatement";
        case NodeKind::ContinueStatement: return "ContinueStatement";
        case NodeKind::ReturnStatement: return "ReturnStatement";
        case NodeKind::Parameter: return "Parameter";
        case NodeKind::Block: return "Block";
        case NodeKind::ExpressionStatement: return "ExpressionStatement";
        case NodeKind::Identifier: return "Identifier";
        case NodeKind::TypeReference: return "TypeReference";
        case NodeKind::NumberLiteral: return "NumberLiteral";
        case NodeKind::StringLiteral: return "StringLiteral";
        case NodeKind::BooleanLiteral: return "BooleanLiteral";
        case NodeKind::NullLiteral: return "NullLiteral";
        case NodeKind::UnaryExpression: return "UnaryExpression";
        case NodeKind::BinaryExpression: return "BinaryExpression";
        case NodeKind::AssignmentExpression: return "AssignmentExpression";
        case NodeKind::CallExpression: return "CallExpression";
        case NodeKind::MemberExpression: return "MemberExpression";
        case NodeKind::IndexExpression: return "IndexExpression";
        case NodeKind::GroupingExpression: return "GroupingExpression";
    }
    return "Unknown";
}
}
