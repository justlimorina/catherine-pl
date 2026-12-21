# Catherine Repository Structure Draft

*   **Author:** Michael Vu
*   **Status:** Draft
*   **Date:** 2026-12-21

--------------------------------------------------------------------------------

## Overview

Catherine currently has only documentation sketches under `docs/`. Before
writing lexer, parser, compiler, or interpreter code, the repository needs a
simple folder layout that keeps shared frontend code, the compiler backend, the
interpreter runtime, standard library sources, examples, and tests cleanly
separated.

## The Problem

Without an agreed directory structure:

*   Parser and syntax logic risk being duplicated between the compiler and
    interpreter.
*   Draft design notes, final specs, and runnable Catherine examples get mixed
    together.
*   New contributors or future sessions have no predictable place to add a
    standard library module or regression test.

## Goals

*   Share one frontend (`lexer`, `parser`, `ast`, `sema`) between both the
    compiler and the interpreter.
*   Keep `docs/draft/` for general language/repo/stdlib drafts and
    `docs/compiler-draft/` for compiler and interpreter design drafts.
*   Make the layout small enough for a solo developer to navigate without deep
    nesting.

## Non-Goals

*   Setting up a monorepo build system (Bazel, Nx, Turborepo) at this stage.
*   Defining package manager directories (`vendor/`, registry cache) before a
    package format exists.
*   Committing to a specific host implementation language build tool beyond
    showing where source code lives.

## Open Questions

Resolved for v0:

*   **Host implementation language**: `C++17` (matches the compiler target and
    shares runtime headers).
*   **Source file extension**: `.rine`.

Still open:

*   **Question 1**: Should `stdlib/` contain pure Catherine wrapper files,
    C++ runtime bindings, or both?

## Critical User Journeys (CUJs)

### CUJ 1: Adding a New Language Construct

*   **Given**: A developer adds a new keyword or expression form to Catherine.
*   **When**: The developer updates `src/frontend/` (lexer, parser, AST).
*   **Then**: Both `src/compiler/` and `src/interpreter/` consume the same AST
    definition without duplicating grammar rules.

### CUJ 2: Checking a Draft vs. Running an Example

*   **Given**: A learner or contributor opens the repository root.
*   **When**: They look for syntax examples or design notes.
*   **Then**: Design drafts are clearly split into `docs/draft/` (general) and
    `docs/compiler-draft/` (compiler/interpreter), while runnable examples live
    in `examples/`.

## Technical Plan (Architecture)

```text
catherine-pl/
├── docs/
│   ├── init.txt                     # Initial syntax sketch
│   ├── examplestruct.txt            # End-to-end sample structure
│   ├── draft/                       # General language & repo drafts
│   │   └── repo_structure_draft.md
│   ├── lib-draft/                   # Standard library drafts
│   │   ├── design_draft.md
│   │   ├── basic.txt
│   │   ├── cleaning.txt
│   │   ├── math.txt
│   │   ├── text.txt
│   │   └── list.txt
│   └── compiler-draft/              # Compiler and interpreter design drafts
│       ├── compiler_design_draft.md
│       └── interpreter_design_draft.md
├── src/
│   ├── frontend/                    # Shared by compiler and interpreter
│   │   ├── lexer/                   # Source text -> tokens
│   │   ├── parser/                  # Tokens -> AST
│   │   ├── ast/                     # AST node definitions
│   │   └── sema/                    # Scope & basic type checking
│   ├── compiler/                    # AST -> C++ transpiler / build driver
│   │   ├── codegen_cpp/             # Emits readable C++ source
│   │   └── driver/                  # Invokes C++ compiler (g++/clang++)
│   ├── interpreter/                 # AST -> direct execution (REPL / script)
│   │   ├── env/                     # Variable & object scopes
│   │   ├── runtime/                 # Values, built-ins, `clear`/`cls`/`end`
│   │   └── eval/                    # Tree-walking evaluator
│   └── cli/                         # Unified entry point (`catherine run/build`)
├── stdlib/                          # Standard library implementations
│   ├── basic/
│   ├── cleaning/
│   ├── math/
│   ├── text/
│   └── list/
├── examples/                        # Small runnable Catherine sample programs
├── tests/
│   ├── frontend/                    # Lexer, parser, AST, sema tests
│   ├── compiler/                    # Codegen & compiled-output tests
│   ├── interpreter/                 # Evaluator & REPL behavior tests
│   └── parity/                      # Same program -> same output in both modes
└── README.md
```

### Parity Strategy

The `tests/parity/` directory is the key safeguard against drift: every sample
program should produce identical stdout and exit codes when executed through
both `catherine run` (interpreter) and `catherine build` (compiler).

## Alternatives Considered

### Alternative A: Separate Top-Level `catherine-compiler/` and `catherine-interpreter/` Projects

*   **Pros**: Complete build decoupling between the two engines.
*   **Cons**: Doubles grammar maintenance and increases the risk of subtle
    language divergences between interpreted and compiled modes.
*   **Reason for Rejection**: A single repo with a shared `src/frontend/` keeps
    one source of truth for Catherine's syntax.

### Alternative B: Flat `src/` Folder Without Subdirectories

*   **Pros**: Very fast to start when there are only 2–3 files.
*   **Cons**: Quickly blurs frontend, codegen, and runtime code once
    `basic`, `cleaning`, and classes are implemented.
*   **Reason for Rejection**: Grouping into `frontend/`, `compiler/`,
    `interpreter/`, and `cli/` is still shallow while staying organized as the
    project grows.

--------------------------------------------------------------------------------

## Detailed Implementation Plan

### Target Directories to Create Later (When Coding Begins)

*   `src/frontend/` (`lexer/`, `parser/`, `ast/`, `sema/`) — Shared pipeline.
*   `src/compiler/` (`codegen_cpp/`, `driver/`) — C++ code generation backend.
*   `src/interpreter/` (`env/`, `runtime/`, `eval/`) — Direct AST execution.
*   `src/cli/` — Single CLI exposing `run`, `build`, `check`, and `repl`.
*   `stdlib/` — Implementations matching `docs/draft/*.txt`.
*   `examples/` and `tests/parity/` — Sample programs and cross-engine checks.

### Verification Plan

*   Verify every top-level directory has a single clear responsibility.
*   Ensure CI (once added) runs `tests/parity/` against both engines.

--------------------------------------------------------------------------------

*Drafted with EGM*
