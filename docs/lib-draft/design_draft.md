# Catherine Standard Library Draft

*   **Author:** Michael Vu
*   **Status:** Draft
*   **Date:** 2026-12-21

--------------------------------------------------------------------------------

## Overview

Catherine is a C++-inspired programming language designed to reduce syntax
friction for beginners. Existing notes in `docs/init.txt` and
`docs/examplestruct.txt` reference two standard libraries (`basic` and
`cleaning`) but do not define their contracts or cover common beginner tasks
such as input, strings, math, and lists.

This draft outlines a minimal, consistent core standard library under
`docs/draft/`, aligned with the cleaned-up syntax (consistent semicolons `;`,
`bool`, `void`, `=`, comma-separated parameters, `()` on method declarations,
and separated `clear` vs `cls`).

## The Problem

Right now, Catherine only sketches output (`echo`), basic classes, and three
lifecycle commands (`clear`, `clear all`, `cls`, `end`). Without a small,
predictable standard library contract:

*   Learners cannot write interactive programs (no input function).
*   Basic operations (math, string manipulation, lists, type conversion) would
    either be missing or invented inconsistently per example.
*   Implementers building the parser or C++ transpiler have no clear list of
    built-in symbols and signatures to target.

## Goals

*   Define a small set of 5 focused standard library modules that cover ~90% of
    beginner programming exercises: `basic`, `cleaning`, `math`, `text`, and
    `list`.
*   Keep every signature consistent with Catherine's core syntax rules (`;`,
    `bool`, `void`, `,`, `()`).
*   Avoid overloading one keyword with unrelated meanings (as happened with
    `clear` before separating `cls`).
*   Keep each module easy to map directly onto standard C++ headers during an
    initial transpiler or interpreter prototype.

## Non-Goals

*   Designing networking, concurrency, graphics, or GUI libraries in this draft.
*   Replacing all of the C++ STL (`std::chrono`, regex, templates, iterators).
*   Finalizing compiler/runtime memory management internals beyond user-facing
    behavior of `cleaning`.
*   Deciding file I/O permissions or sandboxing rules yet.

## Open Questions

All initial design questions for v0 have been resolved:

*   **Implicit `lib basic;`**: `lib basic;` is imported automatically in every
    program; writing `lib basic;` explicitly remains allowed and harmless.
*   **Function overloading**: Supported in `sema` by arity and parameter types
    (aligned with C++17).
*   **`clear` semantics**: `clear x;` resets `x` to its default value (`0`,
    `0.0`, `false`, `""`, or default-constructed object). `clear all;` resets
    only variables in the current scope.
*   **Typed lists**: `list<T>` syntax (e.g., `list<int>`, `list<string>`),
    mapping directly to `std::vector<T>`.
*   **`end;` exit code**: Defaults to `0`; `end(int code);` is supported.

## Critical User Journeys (CUJs)

### CUJ 1: Interactive Beginner Program

*   **Given**: A learner includes `lib basic;` and `lib text;`.
*   **When**: The learner reads a name with `read`, trims whitespace, and prints
    a greeting with `echo`.
*   **Then**: Input, string cleanup, and formatted output work with predictable
    types and no C++ stream boilerplate (`std::cin`, `std::cout`).

### CUJ 2: Simple Calculation & Condition Check

*   **Given**: A learner includes `lib basic;` and `lib math;`.
*   **When**: The learner parses text input to numbers using `toInt` / `toFloat`
    and computes `sqrt`, `pow`, or `max`.
*   **Then**: Numeric helpers behave identically to their standard C++
    equivalents without requiring manual `<cmath>` includes or casts.

### CUJ 3: Safe Cleanup & Program Exit

*   **Given**: A learner includes `lib cleaning;`.
*   **When**: The learner resets variables with `clear a, b;`, clears the
    terminal with `cls;`, or exits early with `end;`.
*   **Then**: Variable resets never accidentally wipe the screen, and `cls;`
    never wipes program state.

## Technical Plan (Architecture)

Each module is kept flat (no nested namespaces in v0) and maps directly to a
small set of C++ standard library primitives so the first implementation stays
simple.

```text
+-------------------------------------------------------------------+
|                      Catherine User Program                       |
|  lib basic;  lib cleaning;  lib math;  lib text;  lib list;       |
+-------------------------------------------------------------------+
         |            |           |          |          |
         v            v           v          v          v
   +----------+ +------------+ +------+ +--------+ +--------+
   |  basic   | |  cleaning  | | math | |  text  | |  list  |
   +----------+ +------------+ +------+ +--------+ +--------+
         |            |           |          |          |
         v            v           v          v          v
   <iostream>    reset/exit    <cmath>   <string>   <vector>
   <string>      term clear    <alg>     <cctype>   <alg>
```

### Proposed Module Set (Draft Files)

*   `docs/draft/basic.txt` — Core I/O (`echo`, `echo -n`, `read`) and basic
    type conversions (`toInt`, `toFloat`, `toString`, `toBool`).
*   `docs/draft/cleaning.txt` — State reset (`clear`, `clear all`), terminal
    clear (`cls`), and immediate exit (`end`).
*   `docs/draft/math.txt` — Constants (`PI`, `E`) and core numeric helpers
    (`abs`, `min`, `max`, `pow`, `sqrt`, `floor`, `ceil`, `round`).
*   `docs/draft/text.txt` — String helpers (`len`, `upper`, `lower`, `trim`,
    `contains`, `replace`, `split`, `sub`).
*   `docs/draft/list.txt` — Dynamic list operations (`push`, `pop`, `get`,
    `set`, `len`, `contains`, `removeAt`).

### Naming & Syntax Rules Applied

*   Statements end with `;`.
*   Functions and methods always declare `()`, including zero-argument ones.
*   Parameters are separated with `,`.
*   Boolean type is `bool`; no-return functions use `void`.
*   Module names are single lowercase words (`basic`, `cleaning`, `math`,
    `text`, `list`).

## Alternatives Considered

### Alternative A: Bundle Everything Inside `lib basic;`

*   **Pros**: Beginners only ever write one `lib` line (or none).
*   **Cons**: Larger initial namespace, harder to tell which symbols belong to
    core I/O vs math/text/collections, and encourages monolithic runtime code.
*   **Reason for Rejection**: Keeping 5 tiny, topic-named modules is still easy
    for learners to read while separating concerns cleanly.

### Alternative B: Mirror C++ Header Names (`iostream`, `cmath`, `vector`)

*   **Pros**: Familiar to experienced C++ developers.
*   **Cons**: Defeats Catherine's goal of being simpler for beginners than C++
    and leaks historical C/C++ naming (`cmath`, `cctype`, `cstdlib`).
*   **Reason for Rejection**: Plain everyday words (`basic`, `math`, `text`,
    `list`, `cleaning`) match Catherine's learner-first tone better.

### Alternative C: Keep `clear` Overloaded for Variables and Screen

*   **Pros**: One fewer keyword to remember (`cls` omitted).
*   **Cons**: Same keyword mutates either program memory or terminal display
    depending on arguments; easy mistake for beginners.
*   **Reason for Rejection**: Separating `clear` (variables) and `cls` (screen)
    removes the ambiguity with zero runtime cost.

--------------------------------------------------------------------------------

## Non-Functional Requirements

*   **Simplicity**: Every standard function should be explainable in a single
    line of documentation.
*   **Portability**: `cls;` behavior differs across Windows and POSIX terminals;
    the runtime should avoid shelling out blindly to platform-specific commands.

--------------------------------------------------------------------------------

## Detailed Implementation Plan

### Target Files Created in This Draft

#### 1. `docs/draft/design_draft.md` (Create)

*   **Type / Scope**: Design Specification (Draft)
*   **Proposed Changes**: Document module boundaries, syntax conventions, open
    questions, CUJs, architecture diagram, and alternatives.

#### 2. `docs/draft/basic.txt` (Create)

*   **Type / Scope**: Stdlib Sketch (`lib basic;`)
*   **Proposed Changes**: Define I/O (`echo`, `echo -n`, `read`) and type
    conversion helpers (`toInt`, `toFloat`, `toString`, `toBool`).

#### 3. `docs/draft/cleaning.txt` (Create)

*   **Type / Scope**: Stdlib Sketch (`lib cleaning;`)
*   **Proposed Changes**: Define `clear`, `clear all`, `cls`, and `end`.

#### 4. `docs/draft/math.txt` (Create)

*   **Type / Scope**: Stdlib Sketch (`lib math;`)
*   **Proposed Changes**: Define math constants and common functions.

#### 5. `docs/draft/text.txt` (Create)

*   **Type / Scope**: Stdlib Sketch (`lib text;`)
*   **Proposed Changes**: Define common string manipulation helpers.

#### 6. `docs/draft/list.txt` (Create)

*   **Type / Scope**: Stdlib Sketch (`lib list;`)
*   **Proposed Changes**: Define beginner-friendly list operations.

### Verification Plan

*   Review all `.txt` sketches in `docs/draft/` for strict consistency with
    `docs/examplestruct.txt` and `docs/init.txt` (`;`, `bool`, `void`, `,`,
    `()`).
*   Resolve open questions (implicit vs explicit `basic`, `clear` semantics,
    generic `list` syntax) before implementing parser/runtime bindings.

--------------------------------------------------------------------------------

*Drafted with EGM*
