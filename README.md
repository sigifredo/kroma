# Kroma

![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)

Kroma is a programming language for artists, creators and developers who want to experiment with interactive and generative media, with a small, expressive syntax inspired by Python and JavaScript. It is currently a prototype: an interpreter written in C++23 with a REPL and a file mode, implementing a subset of the language.

## Status

Working:

- `let` and `const` variables with block scope.
- Numbers, strings, `null` and lists, with `+ - * /` arithmetic and string concatenation.
- F-strings: `f"Hello, {name}"`.
- Inclusive ranges with an optional step: `1..10 by 3`.
- List indexing, including negative indices: `list[-1]`.
- `if` and `else` with a parenthesized condition and a braced body.

Not working or incomplete: the `true` and `false` literals, comparisons, grouping parentheses, `else if`, functions, loops, classes and modules. The full analysis and the plan to address it are in [docs/](docs/README.md).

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

- CMake 3.10 or later.
- A compiler with C++23 support (recent GCC or Clang).
- GNU readline and its development headers (for example, `libreadline-dev` on Debian and Ubuntu).
- For the tests: [Catch2](https://github.com/catchorg/Catch2) v3 in `third_party/Catch2`. That directory is not part of the repository and must be copied or cloned there.

## Building

Build directories live inside `build/`, one per mode.

Debug mode (the default, with `-Wall -Wextra -pedantic`):

```bash
cmake -S . -B build/debug
cmake --build build/debug -j 8
```

Release mode:

```bash
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/release -j 8
```

The executable is placed in `build/<mode>/bin/kroma`.

## Usage

Run a file:

```bash
build/debug/bin/kroma example.kro
```

Start the REPL (no arguments). Each line is evaluated separately; `exit` or `quit` closes it:

```bash
build/debug/bin/kroma
```

Options:

| Option | Description |
| --- | --- |
| `filename` | `.kro` file to run; if omitted, the REPL starts |
| `-d`, `--debug` | Shows the tokens and, in the REPL, the syntax tree and the variables |
| `-h`, `--help` | Shows the help message |

## Tests

The unit tests use Catch2 v3 and are enabled with `BUILD_TESTS`:

```bash
cmake -S . -B build/debug -DBUILD_TESTS=ON
cmake --build build/debug -j 8
build/debug/bin/kroma_tests
```

They can also be run with CTest:

```bash
ctest --test-dir build/debug
```

## Repository layout

| Path | Contents |
| --- | --- |
| `src/`, `include/` | Interpreter code: scanner, parser, AST (`include/expressions`, `include/stmt`), interpreter, values, REPL and command line |
| `tests/` | Unit tests with Catch2 |
| `config/` | CMake configuration (build, macOS, tests) |
| `documentation/` | Language specification and grammar |
| `docs/` | Analysis of the current state, defect catalog and roadmap |
| `TODO.md` | Implementation priorities |

## Documentation

- [Analysis and improvement plan](docs/README.md)
- [Current state](docs/current-state.md)
- [Defect catalog](docs/fixes.md)
- [Roadmap](docs/roadmap.md)
- [Language specification](documentation/specification.md) and [grammar](documentation/grammar.md): they partly describe a syntax different from the implemented one; the discrepancy is analyzed in [docs/current-state.md](docs/current-state.md)

## License

MIT. See the [LICENSE](LICENSE) file.
