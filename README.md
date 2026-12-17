# Kroma

![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)

Kroma is a programming language for artists, creators and developers who want to experiment with interactive and generative media, with a small, expressive syntax inspired by Python and JavaScript. It is currently a prototype: an interpreter written in C++23 with a REPL and a file mode, implementing a subset of the language.

## Status

Working:

- `let` and `const` variables with block scope, and `#` comments.
- Numbers, booleans, strings, `null` and lists, with `+ - * / %`, comparisons, `and`, `or`, `!` and grouping.
- F-strings: `f"Hello, {name}"`, with `{{` and `}}` as literal braces.
- Inclusive ranges with an optional step: `1..10 by 3`.
- List indexing and assignment, including negative indices: `list[-1]`, `list[0] = 5`.
- `if`, `else if` and `else` with a parenthesized condition.
- Errors with file, line, column and the offending source line; exit codes 0, 64, 65, 66 and 70.

Not available yet: functions, loops, maps, classes and modules. The parser reports them with a "not supported yet" error. The plan is in [docs/](docs/README.md).

## Example

```kroma
let name = "world";
const factor = 3;

print f"Hello, {name}";
print 1..10 by 3;

let list = [10, 20, 30];
print list[-1];

{
    let double = factor * 2;
    print f"Double is {double}";
}
```

Saved as `example.kro` and run, it prints:

```
Hello, world
[1, 4, 7, 10]
30
Double is 6
```

## Requirements

- CMake 3.20 or later.
- A compiler with C++23 support (recent GCC or Clang).
- GNU readline and its development headers (for example, `libreadline-dev` on Debian and Ubuntu).
- For the tests: [Catch2](https://github.com/catchorg/Catch2) v3. CMake uses `third_party/Catch2` if it exists, then an installed copy, and otherwise downloads it (`-DKROMA_FETCH_CATCH2=ON` forces the download).

## Building

Build directories live inside `build/`, one per mode.

Debug mode (the default, with `-Wall -Wextra -Wpedantic`):

```bash
cmake -S . -B build/debug
cmake --build build/debug -j 8
```

Release mode:

```bash
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/release -j 8
```

Other options: `-DKROMA_SANITIZE=ON` (AddressSanitizer and UBSan, for example in `build/asan`) and `-DKROMA_WERROR=ON` (warnings as errors).

The executable is placed in `build/<mode>/bin/kroma`.

## Usage

Run a file:

```bash
build/debug/bin/kroma example.kro
```

Run a piece of code:

```bash
build/debug/bin/kroma -e 'print 1..5;'
```

Start the REPL (no arguments). Input with unclosed brackets continues on the next line (`... `); `exit`, `quit` or `Ctrl+D` close it and `Ctrl+C` discards the current input:

```bash
build/debug/bin/kroma
```

Options:

| Option | Description |
| --- | --- |
| `filename` | `.kro` file to run; if omitted, the REPL starts |
| `-e`, `--eval` | Runs the given code instead of a file |
| `-d`, `--debug` | Shows the tokens and the syntax tree (and, in the REPL, the variables) |
| `-V`, `--version` | Shows the version |
| `-h`, `--help` | Shows the help message |

Exit codes: `0` success, `64` invalid command line, `65` lexical or syntax errors, `66` file not found, `70` runtime error.

## Tests

The tests use Catch2 v3 and are enabled with `BUILD_TESTS`. They include unit tests and `.kro` scripts in `tests/e2e/` compared with their expected output and exit code:

```bash
cmake -S . -B build/debug -DBUILD_TESTS=ON
cmake --build build/debug -j 8
build/debug/bin/kroma_tests
```

They can also be run with CTest, which also runs the end-to-end scripts and checks that every header compiles on its own:

```bash
ctest --test-dir build/debug
```

## Repository layout

| Path | Contents |
| --- | --- |
| `src/`, `include/` | Interpreter code: scanner, parser, AST (`include/expressions`, `include/stmt`), interpreter, values, REPL and command line |
| `tests/` | Unit tests with Catch2 (`src/`) and end-to-end `.kro` scripts (`e2e/`) |
| `config/` | CMake configuration (build, macOS, readline, tests) |
| `docs/` | Language specification and grammar, current state, defect catalog, decisions and roadmap |
| `.github/workflows/` | CI workflow (manual trigger) |
| `TODO.md` | Implementation priorities |

## Documentation

- [Language specification](docs/specification.md) and [grammar](docs/grammar.md)
- [Current state](docs/current-state.md)
- [Defect catalog](docs/fixes.md)
- [Design decisions](docs/decisions.md)
- [Roadmap](docs/roadmap.md)

## License

MIT. See the [LICENSE](LICENSE) file.
