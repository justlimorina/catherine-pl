# Catherine Compiler Design Draft

*   **Author:** Michael Vu
*   **Status:** Draft
*   **Date:** 2026-12-21

--------------------------------------------------------------------------------

## Overview

This draft outlines the architecture for Catherine's ahead-of-time compiler
(`catherine build`). Rather than targeting raw assembly or LLVM IR on day one,
the initial compiler transpiles Catherine's validated AST into clean, readable
C++ and delegates final binary generation to the host C++ compiler (`g++` or
`clang++`).

## The Problem

Writing a full native backend (LLVM IR, register allocation, ABI handling,
linker flags) before Catherine's syntax settles would slow iteration down and
bury beginner-language design decisions inside low-level compiler plumbing.

At the same time, learners and developers still want:

*   A real standalone executable they can run outside the interpreter.
*   Readable error messages referencing Catherine lines, not raw C++ template
    errors.
*   Predictable runtime behavior matching the interpreter.

## Goals

*   Consume the shared `src/frontend/` AST and semantic-check output directly.
*   Emit readable C++ source code (`.cpp`) for easy debugging and inspection
    (`--emit-cpp`).
*   Map each Catherine stdlib module (`basic`, `cleaning`, `math`, `text`,
    `list`) to thin C++ runtime headers.
*   Keep generated binaries matching interpreter output on `tests/parity/`.

## Non-Goals

*   Writing an LLVM or custom x86_64/ARM64 backend in v0.
*   Implementing aggressive optimization passes (rely on host C++ compiler flags
    such as `-O2` when needed).
*   Supporting C++ template metaprogramming inside Catherine source files.

## Open Questions

Resolved for v0:

*   **Target C++ standard**: `C++17`.
*   **Intermediate `.cpp` handling**: Deleted automatically after compilation
    unless `--emit-cpp` is passed.

Still open:

*   **Question 1**: How should `clear all;` work in compiled C++ — emit explicit
    reset calls for all local variables declared in the current scope?
*   **Question 2**: How should `echo` handle mixed interpolation like
    `"Allowing drinking: ${t1.yesno() | "yes", "no"}"` (helper function vs
    expanded ternary expression)?

## Critical User Journeys (CUJs)

### CUJ 1: Compile a Simple Catherine Program

*   **Given**: A valid file `hello.rine` using `lib basic;` and `class test`.
*   **When**: The user runs `catherine build hello.rine -o hello`.
*   **Then**: The frontend parses and checks `hello.rine`, emits C++, invokes
    `g++`/`clang++`, and produces an executable `./hello`.

### CUJ 2: Friendly Compile-Time Error

*   **Given**: A program with a missing `"` or unknown variable `n` inside a
    method.
*   **When**: The user runs `catherine build broken.rine`.
*   **Then**: `src/frontend/` rejects the code with the Catherine file name,
    line, and column before C++ generation ever runs.

## Technical Plan (Architecture)

```text
  source.rine
      |
      v
+-------------+     +--------------+     +-------------------+
|   Lexer     | --> |    Parser    | --> | Semantic Checker  |
| (frontend)  |     |  (frontend)  |     |    (frontend)     |
+-------------+     +--------------+     +-------------------+
                                                   |
                                          validated AST
                                                   |
                                                   v
                                        +---------------------+
                                        |   C++ Codegen       |
                                        |  (codegen_cpp)      |
                                        +---------------------+
                                                   |
                                           generated .cpp
                                                   |
                                                   v
                                        +---------------------+
                                        | Host C++ Compiler   |
                                        |  (g++ / clang++)    |
                                        +---------------------+
                                                   |
                                                   v
                                            native binary
```

### Core Translation Rules (v0 Sketch)

*   `lib basic;` -> `#include <catherine/basic.hpp>`
*   `echo "Hi ${name}";` -> `cath_echo(std::string("Hi ") + cath_str(name));`
*   `echo -n "...";` -> `cath_echo_n(...);`
*   `${cond | "yes", "no"}` -> `((cond) ? std::string("yes") : std::string("no"))`
*   `class test { private: ... public: ... }` -> C++ `struct test { private: ... public: ... };` (matches Catherine's `public`-by-default rule!)
*   `test t1 ["Ed", 23];` -> `test t1("Ed", 23);`
*   `clear a, b;` -> `cath_clear(a); cath_clear(b);`
*   `cls;` -> `cath_cls();`
*   `end;` -> `return 0;` (inside `main`) or `std::exit(0);` (inside functions)

### Error Reporting Boundary

All syntax errors, missing semicolons, unknown identifiers, and type mismatches
must be caught in `src/frontend/sema/`. If the emitted C++ ever fails to
compile, treat that as a compiler bug in `codegen_cpp`, not a user error.

## Alternatives Considered

### Alternative A: Direct LLVM IR Backend

*   **Pros**: Full control over IR, optimizations, and cross-compilation
    without invoking an external C++ compiler.
*   **Cons**: Heavy dependency footprint, steep setup cost, and slower early
    language iteration.
*   **Reason for Rejection**: Transpiling to C++ aligns directly with
    Catherine's roots and gets runnable native binaries much faster.

### Alternative B: Custom Bytecode VM Only (No Native Compiler)

*   **Pros**: Simpler than emitting native code or managing external C++
    toolchains.
*   **Cons**: Does not deliver native executables or let learners inspect the
    generated C++ equivalent of their code.
*   **Reason for Rejection**: A C++ transpiler fulfills both the native build
    goal and the educational bridge from Catherine to C++.

--------------------------------------------------------------------------------

## Detailed Implementation Plan

### Planned Components Under `src/compiler/`

#### 1. `src/compiler/codegen_cpp/`

*   Walk validated AST nodes and emit formatted C++ code with runtime header
    includes corresponding to each `lib` import.
*   Support `--emit-cpp` flag to inspect generated output directly.

#### 2. `src/compiler/driver/`

*   Locate `g++` or `clang++` on `PATH`.
*   Invoke compilation against the Catherine C++ runtime headers and report a
    clear error if no C++ compiler is installed.

### Verification Plan

*   Golden tests comparing generated `.cpp` snippets for classes, string
    interpolation, `clear`/`cls`/`end`, and `lib` imports.
*   End-to-end tests in `tests/parity/` confirming compiled binaries match the
    interpreter's stdout and exit code.

--------------------------------------------------------------------------------

*Drafted with EGM*
