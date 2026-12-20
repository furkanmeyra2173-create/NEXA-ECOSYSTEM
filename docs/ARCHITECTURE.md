# NEXA Ecosystem — Initial Architecture

**Status:** Draft. This document records the current project direction; it is not a claim that these systems exist yet.

## 1. Product boundaries

The ecosystem is one integrated product with clear internal subsystems:

| Subsystem | Responsibility |
|---|---|
| NEXA Plus | Language syntax, type system, modules, errors, concurrency and language semantics |
| NEXA Compiler | Front end, intermediate representation, optimization and target back ends |
| NEXA Bytecode + VM | Portable bytecode format, verifier, runtime and debugging |
| NEXA Runtime | Memory, threads, I/O, platform abstraction and standard runtime services |
| NEXA Standard Library | Core collections, text, math, files, networking, UI, graphics, audio, data and security APIs |
| NEXA Engine | Rendering, scene graph, physics, input, audio, animation, resources and tools |
| NEXA Modeler | Mesh editing, sculpting, materials, UVs, rigging and animation authoring |
| NEXA Studio | Unified project, code, scene, asset, build and debugging workspace |

## 2. Compilation model

The intended pipeline is:

`source (.nexa) → lexer → parser → AST → semantic analysis → typed IR`

From the typed intermediate representation, the toolchain will support two execution routes:

- **Native route:** target-specific code generation and linking for supported Android, Windows and Linux targets.
- **Portable route:** NEXA bytecode generation, bytecode validation, then execution by the NEXA VM.

The two routes must share language semantics and conformance tests. They must not silently behave differently.

## 3. Platform strategy

Initial targets:
- Android (first development and test environment; ARM64 device focus)
- Windows
- Linux

Platform-specific facilities will be isolated behind interfaces. Cross-compilation will be introduced only after the compiler has a stable host build and repeatable tests.

## 4. Language design direction

Current agreed direction:
- Source extension: `.nexa`
- Beginner-friendly, readable syntax with advanced capabilities
- `let` for immutable bindings and `var` for mutable bindings
- Type inference and explicit type annotations
- `func` and `function` as equivalent function declaration keywords
- Both `class` and `object` constructs, with distinct documented semantics
- Safe automatic memory management by default, plus carefully scoped explicit low-level memory APIs
- General-purpose language, not game-only

The exact semantics of `object`, mutability, ownership, manual memory operations, concurrency and error handling remain design decisions to specify before implementation.

## 5. Original technology and external interfaces

NEXA will own its language, compiler, VM, engine, modeler and integrated workflow. It may call documented platform APIs and hardware interfaces. “From scratch” does not require writing operating-system kernels, GPU drivers, or device firmware.

## 6. Engineering gates

A subsystem is considered implemented only when:
1. Its behavior is specified.
2. It has automated tests.
3. It builds reproducibly on its declared targets.
4. Errors are reported clearly.
5. Documentation matches the implementation.
