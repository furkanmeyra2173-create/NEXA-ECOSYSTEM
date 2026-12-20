# NEXA Compiler

This is the C++20 bootstrap implementation for the NEXA Plus language.

## Build and test

Requirements: CMake 3.20+ and a C++20 compiler.

    cmake -S compiler -B build
    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure

## Current milestone: bytecode generator foundation (0.5.0)

The compiler includes a lexer, AST parser, introductory semantic analysis,
an initial three-address IR, and an IR-to-bytecode generation pass.

The bytecode generator maps supported IR operations to a defined instruction
set: typed constants, variable loads/stores/declarations, unary and binary
operations, function calls, member/index access, parameters, and returns.
Each function receives its own instruction sequence with program-counter
indices. Source line and column locations are retained for diagnostics.
Unsupported IR operations are reported as generation errors rather than
silently discarded.

## CLI

    nexa program.nexa
    nexa program.nexa --ast
    nexa program.nexa --tokens
    nexa program.nexa --ir
    nexa program.nexa --bytecode
    nexa --version

The `--bytecode` option prints the generated NEXA bytecode listing after
syntax and semantic validation.

## Important scope

This milestone defines and emits a readable bytecode instruction listing.
It does not yet serialize a stable binary bytecode file, execute bytecode,
or provide a virtual machine, optimizer, or native machine-code backend.
Those are separate follow-on milestones.

The parser/IR currently support a deliberately small language subset.
Control flow (if/loops), explicit return statements, richer type inference,
and corresponding branch/stack instructions must be implemented before
real-world programs can execute on a VM.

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
