# Catherine Interpreter Design Draft

*   **Author:** Michael Vu
*   **Status:** Draft
*   **Date:** 2026-12-21

--------------------------------------------------------------------------------

## Overview

This draft outlines Catherine's interpreter (`catherine run` and
`catherine repl`). It executes the validated AST directly with a tree-walking
evaluator so beginners can run scripts and experiment interactively without
waiting for a C++ compiler step.

## The Problem

Asking beginners to wait for `g++`/`clang++` on every 5-line exercise adds
friction and requires a working C++ toolchain just to print `"Hello World"`.
An interpreter removes that barrier while sharing the exact same frontend rules
as the compiler.

## Goals

*   Execute scripts immediately via `catherine run file.rine`.
*   Provide an interactive prompt (`catherine repl`) for trying `echo`,
    variables, math, and classes one line at a time.
*   Reuse `src/frontend/` so syntax and error messages match `catherine build`.
*   Match compiler behavior on all programs in `tests/parity/`.

## Non-Goals

*   Achieving peak runtime speed or JIT compilation in v0.
*   Replacing the C++ compiler backend for distributing standalone binaries.
*   Supporting multi-threaded execution or hot-reloading complex modules in v0.

## Open Questions

Resolved for v0:

*   **`sema` in `catherine run`**: Always run the exact same `sema` pass as
    `catherine build` so error messages stay consistent.
*   **`end;` in REPL**: Exits the REPL session with code `0` (`end(int code);`
    exits with that code).
*   **`clear all;` scope**: Resets only variables in the current scope.

Still open:

*   **Question 1**: In REPL mode, how should multi-line blocks like
    `class test { ... }` be detected before evaluating (brace-depth counting)?

## Critical User Journeys (CUJs)

### CUJ 1: Instant Script Execution

*   **Given**: A learner writes `example.rine` using `lib basic;`, `lib math;`,
    and `echo`.
*   **When**: The learner runs `catherine run example.rine`.
*   **Then**: Output appears immediately with no external C++ compiler needed.

### CUJ 2: Interactive REPL Exploration

*   **Given**: A learner starts `catherine repl`.
*   **When**: They type `int x = 5;`, then `echo x * 2;`, then `clear x;`.
*   **Then**: Each statement runs in the persistent REPL environment and updates
    state predictably.

### CUJ 3: Safe Runtime Errors

*   **Given**: A script calls `toInt("abc")` or divides by zero.
*   **When**: `catherine run` evaluates that expression.
*   **Then**: The interpreter prints a readable runtime error with the
    Catherine line number and exits cleanly instead of crashing.

## Technical Plan (Architecture)

```text
  source.rine / REPL line
           |
           v
  +------------------+
  | Shared Frontend  |  (lexer -> parser -> AST -> sema)
  +------------------+
           |
     validated AST
           |
           v
  +------------------+      +---------------------+
  |   Tree-Walking   | <--> |     Environment     |
  |    Evaluator     |      | (scopes & objects)  |
  +------------------+      +---------------------+
           |
           v
  +------------------+
  | Runtime Values & |  (int, float, bool, string,
  | Stdlib Built-ins |   list, class instance,
  +------------------+   clear, cls, end)
```

### Core Components

*   **`src/interpreter/env/`**: Chain of lexical scope maps (global scope,
    function/method local scope, object field scope).
*   **`src/interpreter/runtime/`**: Tagged value representation (`int`, `float`,
    `bool`, `string`, `list`, `instance`, `void`) plus built-in bindings for
    `basic`, `cleaning`, `math`, `text`, and `list`.
*   **`src/interpreter/eval/`**: Walks AST statements and expressions directly.
    *   `return` and `end;` propagate via lightweight control-flow signals
        (exceptions or status structs) rather than leaking host-language exits.
    *   String interpolation evaluates each `${...}` expression in the current
        environment, including `${cond | "yes", "no"}`.
    *   `clear a, b;` resets only the named bindings in the active scope.
    *   `cls;` emits ANSI escape sequence or platform-safe screen clear.

### Parity Contract with Compiler

Any semantic difference discovered between `eval/` and `codegen_cpp/` is
treated as a bug. Adding a test case to `tests/parity/` locks down the shared
behavior before moving on.

## Alternatives Considered

### Alternative A: Bytecode VM in v0

*   **Pros**: Faster execution than tree-walking and closer to production VMs.
*   **Cons**: Requires designing an instruction set, bytecode compiler, stack
    frame format, and disassembler before the language itself is even stable.
*   **Reason for Rejection**: A tree-walking interpreter is far easier to read,
    debug, and evolve while Catherine's syntax is still changing.

### Alternative B: Interpreter-Only Language (Skip Compiler)

*   **Pros**: Single execution path, zero codegen maintenance.
*   **Cons**: Loses native executables and Catherine's educational connection to
    C++.
*   **Reason for Rejection**: Keeping both engines behind one shared frontend
    gives learners instant feedback while preserving the C++ compilation path.

--------------------------------------------------------------------------------

## Detailed Implementation Plan

### Planned Components Under `src/interpreter/`

#### 1. `src/interpreter/env/`

*   Implement scoped variable lookup, assignment, and `clear` / `clear all`
    reset helpers.

#### 2. `src/interpreter/runtime/`

*   Implement runtime value types, string formatting for interpolation, and
    built-in hooks for `basic`, `cleaning`, `math`, `text`, and `list`.

#### 3. `src/interpreter/eval/`

*   Implement AST evaluation for declarations, expressions, classes/objects,
    methods, `return`, `echo`, `echo -n`, `clear`, `cls`, and `end`.
*   Handle REPL state persistence and clean exit signaling.

### Verification Plan

*   Unit tests for scope shadowing, `clear` vs `cls`, string interpolation,
    division by zero, and `toInt` error reporting.
*   Parity tests in `tests/parity/` confirming interpreter output matches
    compiled binaries produced by `src/compiler/`.

--------------------------------------------------------------------------------

*Drafted with EGM*
