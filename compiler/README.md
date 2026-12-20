# NEXA Compiler

C++20 bootstrap implementation of NEXA Plus.

## Build and test

Requirements: CMake 3.20+ and a C++20 compiler.

    cmake -S compiler -B build
    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure

## Current milestone: NEXA Memory Safety (1.3.0)

The compiler pipeline now includes a lexer, parser, introductory semantic
analysis, three-address IR, bytecode generation, and an initial interpreter
for that bytecode.

The VM currently executes:
- `if` / `else` conditional branches
- Boolean `&&` (AND), `||` (OR), and `!` (NOT) operators
- Short-circuit evaluation: skipped right-hand expressions are never executed
- Boolean-only logical operands and control-flow conditions
- `while` and C-style `for` loops
- `break` and `continue` with correct nested-loop targets
- Integer and floating-point constants
- String, boolean, and null constants
- Function-local variables and parameters, with local shadowing of global names
- Lexical block scopes: nested declarations use independent storage and do not overwrite outer variables
- Mutation of module-level `var` values from called functions
- Local-first assignment resolution: function locals are updated before module globals
- Unary plus and minus (logical NOT is part of the Boolean operator set)
- Numeric arithmetic, modulo and comparisons
- String concatenation and equality comparisons
- User-defined function calls
- Explicit `return` with optional values, early function exit and implicit final-expression return
- The built-in `print(...)` function

The VM has configurable instruction and recursion limits. Runtime failures
include function and source location information. Signed integer addition, subtraction, multiplication, and negation are checked
for overflow instead of invoking undefined behavior. Division by zero and modulo
by zero are reported as runtime errors. Tests cover these failure paths.

Each function call owns an isolated local-value frame. The frame is released
automatically when the call returns or fails, while module globals remain in a
separate store. A configurable per-frame/global value limit prevents unbounded
runtime value-table growth; the default is 65,536 values. Exceeding the limit
produces a source-located runtime error instead of allowing uncontrolled growth.

## CLI

    nexa program.nexa
    nexa program.nexa --ast
    nexa program.nexa --tokens
    nexa program.nexa --ir
    nexa program.nexa --bytecode
    nexa program.nexa --run
    nexa --version

Example:

    let base: Int = 5
    func double(value: Int) -> Int {
        value * 2
    }
    print(double(base))

Run it with `nexa program.nexa --run`; expected output is `10`.

## Current limitations

This is the first executable VM milestone, not a complete language runtime.
Closures, modules,
object/member and index operations, tracing garbage collection, binary bytecode
serialization, optimization, and native machine-code generation are not
implemented yet. Member/index bytecode currently produces a clear VM runtime
error rather than silently doing nothing.

The VM currently uses a register-like temporary representation in its
bytecode interpreter. A compact, versioned binary bytecode format and a
separate verified stack/register execution model are future milestones.
