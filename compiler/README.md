# NEXA Compiler

This is the C++20 bootstrap implementation for the NEXA Plus language.

## Build and test

Requirements: CMake 3.20+ and a C++20 compiler.

    cmake -S compiler -B build
    cmake --build build --config Release
    ctest --test-dir build --output-on-failure

## Current milestone

Version 0.1.0 contains the first lexer: it recognizes the initial NEXA keywords,
identifiers, numeric and string literals, punctuation, operators, and line comments.
The command-line program currently prints tokens for inspection. It is not yet a
complete parser, semantic analyzer, bytecode VM, or native-code compiler.

## Source preview

    let title = "NEXA Plus"
    var version = 1

    func main() {
        print(title)
    }

The syntax shown is a language-design example. Parsing and execution will be added
in later milestones.
