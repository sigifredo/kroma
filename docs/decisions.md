# Design decisions

Decisions that shape the language and the interpreter. Each one applies to the current implementation.

| # | Topic | Decision |
| --- | --- | --- |
| 1 | Syntax | Braces for blocks, `;` ending statements, `fun` for functions, `print` as a statement and `if (condition)` with parentheses. The earlier specification (indentation, `def`, `print(...)`, no `;`) is not implemented |
| 2 | Numbers | A single `double` type. Output uses up to 15 significant digits, so `0.1 + 0.2` prints `0.3` and `3.0` prints `3` |
| 3 | Lists | Reference semantics (`std::shared_ptr`), so assignment shares the list and `a[i] = v` is visible through every alias. Lists that contain themselves are not collected (reference counting) |
| 4 | Truthiness | Only `false` and `null` are falsy; it is the same in `if`, `!`, `and` and `or` |
| 5 | Comments | `#` up to the end of the line |
| 6 | Modulo | `%` follows Python: the result has the sign of the divisor |
| 7 | Messages | Interpreter messages are in English, with the form `name:line:column: Kind: message` |
| 8 | Ranges | End-inclusive, at most 5,000,000 elements; each element is computed as `start + i * step` to avoid accumulating rounding errors |
| 9 | Exit codes | Following `sysexits.h`: 0 success, 64 usage, 65 lexical or syntax error, 66 input file not found, 70 runtime error |
| 10 | Errors before running | Scanner and parser errors are collected, all of them are reported and the program does not run if there is any |
| 11 | Unsupported constructs | Functions, classes, loops, `return`, `break` and `continue` are parsed only to give a clear "not supported yet" error and skip the whole construct |
| 12 | REPL | Top-level redeclaration is allowed; input with unclosed brackets continues on the next line; `Ctrl+C` discards the input and `Ctrl+D` exits |
| 13 | Continuous integration | The GitHub Actions workflow only runs when started by hand; enabling push and pull request triggers is a one-line change in `.github/workflows/ci.yml` |
| 14 | Libraries from other languages | Planned, not implemented: the module system will resolve prefixes (`py.`, `native.`), with a C++ native module interface and an optional CPython bridge behind `KROMA_PYTHON`. The core never depends on Python. Python objects stay opaque and large arrays go through the buffer protocol without copies. The alternatives (C FFI with `dlopen` and libffi, or a separate process over JSON-RPC) can be added later as other native modules |
