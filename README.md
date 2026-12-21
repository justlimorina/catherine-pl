# Catherine Programming Language

**Catherine** (`.rine`) is a beginner-friendly, C++-inspired programming language designed to keep everyday code clean and readable while staying close to C++17 concepts.

Catherine ships with a **single shared frontend** (`lexer`, `parser`, `ast`, `sema`) powering two execution engines:
- **Interpreter (`catherine run` / `catherine repl`)**: tree-walking AST evaluator for instant feedback and learning exercises.
- **Compiler (`catherine build`)**: transpiles validated ASTs to readable C++17 and builds standalone native executables via `g++` or `clang++`.

---

## Features (v0.1.0)

- **File extension**: `.rine`
- **Implicit `lib basic;`**: `echo`, `echo -n`, `input`, `read`, and basic type conversions work immediately without an import line (writing `lib basic;` explicitly is also valid).
- **Consistent C++-like syntax**: semicolons `;`, comma-separated parameters `,`, `bool` / `void`, `=` assignment, and `()` on all method/function declarations.
- **Classes (`public` by default, like C++ `struct`)**: `private:` / `public:` sections, bracket constructor calls `test t1 ["Ed", 23];`, and field/method access control.
- **String interpolation & conditional pipe**: `"Name: ${name} - Allowed: ${t1.yesno() | "yes", "no"}"`.
- **Function & method overloading**: resolved in `sema` by arity and parameter types (with `int -> float` promotion).
- **Control flow & assignment ergonomics**: `if` / `else if` / `else`, `while`, `for`, and range-based `for` (`for int x : nums { ... }`) all accept **optional parentheses**; plus `break;`, `continue;`, `++`/`--`, and compound assignments (`+=`, `-=`, `*=`, `/=`, `%=`).
- **Typed & hybrid lists**: `list<int> nums [10, 20, 30];` (static `std::vector<T>`) and `list mixed [10, 20, "Eva", 90];` (dynamic `catherine::Any`), with `= [...]` list literals, `nums[i]` indexing, `echo nums;` printing, and `check(nums[i]) == int` / `check(nums[i], string)` runtime type checks.
- **Safe variable/screen cleanup (`lib cleaning;`)**:
  - `clear x, y;` resets selected variables to default values.
  - `clear all;` resets only variables in the current scope.
  - `cls;` clears the terminal screen without touching variables.
  - `end;` / `end(code);` exits immediately (default exit code `0`).
- **User libraries**: `lib "helper_math";` loads `helper_math.rine` relative to the importing file.

---

## Quick Example

```catherine
lib basic;
lib cleaning;

class Person {
    private:
        string name;
        int age;
    public:
        Person(string n, int g) {
            name = n;
            age = g;
        }
        void print() {
            echo "Name: ${name} - Age: ${age}";
        }
        bool isAdult() {
            return age >= 21;
        }
}

Person p1 ["Ed", 23];
p1.print();
echo "Allowed: ${p1.isAdult() | "yes", "no"}";

clear p1;
end;
```

More examples live in [`examples/`](./examples/):
- [`examples/hello.rine`](./examples/hello.rine)
- [`examples/person.rine`](./examples/person.rine)
- [`examples/math_demo.rine`](./examples/math_demo.rine)
- [`examples/text_list_demo.rine`](./examples/text_list_demo.rine)
- [`examples/control_flow.rine`](./examples/control_flow.rine) (imports [`examples/helper_math.rine`](./examples/helper_math.rine))
- [`examples/stdlib_extra.rine`](./examples/stdlib_extra.rine) (`file`, `time`, `random`, and `assert`)
- [`examples/hybrid_list_demo.rine`](./examples/hybrid_list_demo.rine) (hybrid `list`, `check(...) == int`, range-`for`, `++`, optional parens)
- [`examples/input_demo.rine`](./examples/input_demo.rine) (`input a, b;`, `input "Name: ", name;`, and `readFloat`)
- [`examples/seconddegree.rine`](./examples/seconddegree.rine) (quadratic equation solver)
- [`examples/algebra_demo.rine`](./examples/algebra_demo.rine) (pure-Catherine `lib algebra;` showcase)

---

## Build & Test

Requirements: `g++` (or `clang++`) with C++17 support and `make`.

```bash
make          # Builds ./build/catherine
make test     # Runs frontend, interpreter, compiler, and parity tests
make clean    # Removes ./build
```

---

## CLI Usage

```bash
# Run a script with the interpreter
./build/catherine run examples/person.rine

# Compile to a native executable (temp .cpp is deleted automatically)
./build/catherine build examples/person.rine -o person

# Compile and keep the generated C++17 source (person.cpp)
./build/catherine build examples/person.rine -o person --emit-cpp

# Type-check only (no execution or build)
./build/catherine check examples/person.rine

# Start the interactive REPL (type 'end;' or Ctrl+D to exit)
./build/catherine repl
```

---

## Standard Library

| Module | Import | Highlights |
| :--- | :--- | :--- |
| `basic` | implicit | `echo`, `echo -n`, `echoErr`, `input`, `assert`, `check`, `read`, `readInt`, `readFloat`, `readBool`, `toInt`, `toFloat`, `toString`, `toBool` |
| `cleaning` | `lib cleaning;` | `clear`, `clear all`, `cls`, `end` |
| `math` | `lib math;` | `PI`, `E`, `abs`, `min`, `max`, `pow`, `sqrt`, `cbrt`, `hypot`, `floor`, `ceil`, `round`, `sin`, `cos`, `tan`, `asin`, `acos`, `atan`, `atan2`, `toRad`, `toDeg`, `log`, `log10`, `log2`, `exp`, `clamp`, `sign`, `gcd`, `lcm` |
| `text` | `lib text;` | `len`, `isEmpty`, `contains`, `indexOf`, `lastIndexOf`, `startsWith`, `endsWith`, `charAt`, `upper`, `lower`, `trimStart`, `trimEnd`, `trim`, `replace`, `sub`, `reverse`, `repeat`, `isDigit`, `isAlpha`, `split`, `join` |
| `list` | `lib list;` | `list<T>` with `len`, `isEmpty`, `push`, `pop`, `get`, `set`, `contains`, `indexOf`, `insert`, `remove`, `removeAt`, `first`, `last`, `reverse`, `sort`, `slice`, `clear` |
| `file` | `lib file;` | `readFile`, `writeFile`, `appendFile`, `fileExists`, `deleteFile` |
| `time` | `lib time;` | `sleep`, `nowMs`, `nowSec` |
| `random` | `lib random;` | `seed`, `randInt`, `randFloat` |
| `algebra` | `lib algebra;` | Pure Catherine ([`stdlib/algebra/algebra.rine`](./stdlib/algebra/algebra.rine)): `solveLinear`, `printLinear`, `solveQuadratic`, `printQuadratic`, `solveSystem2`, `printSystem2`, `isPrime`, `primeFactors`, `divisors`, `factorial`, `nPr`, `nCr`, `fibonacci`, `evalPoly`, `derivPoly`, `sumTo`, `arithmeticSum`, `geometricSum` |

C++17 runtime headers live in [`stdlib/catherine/`](./stdlib/catherine/) and reference signatures live in [`stdlib/`](./stdlib/).

---

## Repository Structure

```text
catherine-pl/
├── docs/
│   ├── init.txt                     # Initial syntax sketch
│   ├── examplestruct.txt            # End-to-end sample structure
│   ├── draft/                       # General repo structure drafts
│   ├── lib-draft/                   # Standard library drafts
│   └── compiler-draft/              # Compiler and interpreter design drafts
├── src/
│   ├── frontend/                    # Shared lexer, AST, parser, sema
│   ├── interpreter/                 # Environment, runtime, tree-walking eval
│   ├── compiler/                    # C++17 codegen and host compiler driver
│   └── cli/                         # `catherine` CLI entry point
├── stdlib/                          # C++17 runtime headers and .rine stubs
├── examples/                        # Runnable .rine example programs
├── tests/                           # Frontend, interpreter, compiler, parity tests
├── Makefile
└── README.md
```

---

## Design Notes

- [Repository structure draft](docs/draft/repo_structure_draft.md)
- [Standard library design draft](docs/lib-draft/design_draft.md)
- [Compiler design draft](docs/compiler-draft/compiler_design_draft.md)
- [Interpreter design draft](docs/compiler-draft/interpreter_design_draft.md)
