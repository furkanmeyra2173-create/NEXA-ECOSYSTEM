# NEXA Plus — Language Design Draft

**Status:** Early draft; syntax examples are proposals until the specification is approved and implemented.

## Identity

- Name: **NEXA Plus**
- File extension: **.nexa**
- Purpose: general-purpose programming (games, mobile and desktop applications, AI tooling, systems software, backend and networking).

## Agreed design choices

| Area | Direction |
|---|---|
| Syntax | Readable, beginner-friendly and original |
| Variables | `let` immutable; `var` mutable |
| Types | Inference and explicit annotations |
| Functions | `func` and `function` aliases |
| Object model | Both `class` and `object`, with distinct semantics to be specified |
| Memory | Safe automatic management by default; advanced explicit control available |
| Compilation | Native code and portable bytecode + VM |
| Platforms | Android, Windows and Linux |

## Illustrative syntax

The following is a design sketch, not a working compiler feature:

```nexa
app "HelloNexa"

func main() {
    let name: String = "Furkan"
    var score = 10

    score = score + 5
    print("Hello " + name)
    print(score)
}
```

Type inference and explicit annotations should both be available:

```nexa
var title = "NEXA"
var count: Int = 3
```

Function keyword aliases:

```nexa
func add(a: Int, b: Int) -> Int {
    return a + b
}

function multiply(a: Int, b: Int) -> Int {
    return a * b
}
```

## Decisions still required

Before freezing version 0.1, specify:
- Whether `object` means singleton, value object, or another construct.
- Integer widths, floating-point rules and overflow behavior.
- Nullability and optional values.
- Ownership, borrowing, lifetimes and explicit allocation rules.
- Error handling and exceptions/results.
- Generics, interfaces/traits and inheritance/composition.
- Async/concurrency model.
- Module and package syntax.
- String interpolation and Unicode behavior.
- ABI and native linking rules.

## Version 0.1 acceptance target

A minimal real implementation should:
1. Read a `.nexa` source file.
2. Tokenize and parse declarations, expressions and blocks.
3. Diagnose syntax and basic type errors with source locations.
4. Execute a small supported subset through an interpreter or VM.
5. Include automated positive and negative tests.

Native compilation and advanced memory controls are later milestones, not prerequisites for the first working language prototype.
