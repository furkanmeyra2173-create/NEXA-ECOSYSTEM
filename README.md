# NEXA Ecosystem

NEXA is a long-term, original software-development ecosystem designed around one integrated toolchain.

## Projects

- **NEXA Plus** — a general-purpose programming language with the `.nexa` source extension.
- **NEXA Compiler** — a compiler toolchain targeting both native machine code and NEXA bytecode.
- **NEXA Runtime / VM** — execution environment for NEXA bytecode.
- **NEXA Engine** — an original 2D/3D game and real-time application engine.
- **NEXA Modeler** — integrated 3D modeling, materials, rigging, and animation tools.
- **NEXA Studio** — the unified development environment connecting the language, engine, and modeler.

## Target platforms

- Android
- Windows
- Linux

The initial development workflow prioritizes Android/Termux, with automated builds and tests for supported desktop targets through CI where practical.

## Engineering principles

1. Build incrementally, with tested milestones.
2. Keep the language specification separate from its implementation.
3. Prefer clear, beginner-friendly syntax without sacrificing advanced capabilities.
4. Keep platform-specific code behind explicit platform interfaces.
5. Do not claim a feature is implemented until it has tests and working evidence.
6. Record architectural decisions and compatibility changes.

## Current status

This repository is at project bootstrap. The language and system specifications are being defined before implementation begins.

See:
- [Architecture](docs/ARCHITECTURE.md)
- [NEXA Plus language draft](docs/NEXA_PLUS_LANGUAGE.md)
- [Roadmap](docs/ROADMAP.md)

## Important

“Built from scratch” means NEXA-owned language semantics, compiler, runtime, engine, modeler, and integrated tools. The implementation may still use documented operating-system interfaces and hardware APIs (for example, graphics, windowing, and filesystem APIs) rather than reimplementing the operating systems.
