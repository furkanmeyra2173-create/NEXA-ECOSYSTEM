# NEXA Compiler

This is the C++20 bootstrap implementation for the NEXA Plus language.

## Build and test

Requirements: CMake 3.20+ and a C++20 compiler.

    cmake -S compiler -B build
    cmake --build build --config Release
    ctest --test-dir build --output-on-failure

## Current milestone: lexer + parser + semantic analysis (0.3.0)

The lexer recognizes the initial NEXA keywords, identifiers, numeric and string
literals, punctuation, operators, and line comments. The parser builds an
abstract syntax tree (AST) for variable declarations, functions and parameters,
class/object declarations, blocks, calls, member/index access, assignments,
unary expressions, and arithmetic/comparison expressions.

The semantic analyzer adds lexical scopes, duplicate and undefined-name checks, `let` immutability, assignment and initializer type compatibility, declared-type validation, function parameter type checks, and function call arity checks. Primitive types currently include `Int`, `Float`, `Number`, `String`, `Bool`/`Boolean`, `Any`, and `Void`; `print(...)` is the first built-in function. Type inference is intentionally introductory and will be expanded as the language grammar grows.\n\nThe CLI supports:

    nexa program.nexa
    nexa program.nexa --ast
    nexa program.nexa --tokens
    nexa --version

The default mode checks syntax and reports source line/column diagnostics.
This milestone does not yet perform type checking, execute code, emit bytecode,
or generate native machine code.

## Syntax preview

    let title: String = "NEXA Plus"
    var version = 2

    func add(a: Int, b: Int) -> Int {
        a + b
    }

    class Player {
        var health = 100
    }

    object Settings {
        let theme = "dark"
    }

This is the initial grammar surface; language semantics and additional
statements (such as conditionals, loops, and returns) will be introduced in
subsequent milestones.
