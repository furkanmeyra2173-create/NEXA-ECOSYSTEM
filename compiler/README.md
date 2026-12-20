# NEXA Compiler

This is the C++20 bootstrap implementation for the NEXA Plus language.

## Build and test

Requirements: CMake 3.20+ and a C++20 compiler.

    cmake -S compiler -B build
    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure

## Current milestone: IR foundation (0.4.0)

The compiler currently includes a lexer, AST parser, introductory semantic
analysis, and an initial three-address intermediate representation (IR).

The IR lowering pass converts supported declarations and expressions into
explicit instructions: constants, loads/stores, unary and binary operations,
function calls, member/index access, parameter declarations, and returns.
Top-level executable statements are placed in a generated
`__module_init` function. Class and object declarations are recorded as
module type declarations.

The IR is an initial compiler-internal representation. It is not yet a
bytecode format, virtual machine, optimizer, or native machine-code backend.
Control-flow constructs and return statements will be added to the language
before the IR grows basic blocks and control-flow edges.

## CLI

    nexa program.nexa
    nexa program.nexa --ast
    nexa program.nexa --tokens
    nexa program.nexa --ir
    nexa --version

The default mode runs syntax and semantic checks. The `--ir` option prints
the lowered intermediate representation after those checks pass.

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

This is an early grammar surface. Conditional statements, loops, return
statements, richer type inference, bytecode, and native code generation remain
future milestones.
