# Roadmap

A phased plan to stabilize Kroma's core and add what is missing. The `C-xx` identifiers refer to [fixes.md](fixes.md) and the `P-n` ones to the priorities in `TODO.md`. Each phase ends with verifiable criteria; no phase is considered closed without its tests. Phases 0 and 1 are complete; the decisions taken are in [decisions.md](decisions.md).

## Principles

1. **First, whatever produces wrong results.** An interpreter that prints `1` for `true` is not a base on which to add functions.
2. **Every change comes with a test.** The fixes in [fixes.md](fixes.md) must arrive with a regression test, preferably end to end, with a `.kro` file and its expected output.
3. **One feature at a time, end to end.** Each feature is closed completely (scanner, parser, AST, interpreter, AST printer, test, documentation) before starting the next.
4. **Document what exists, not what is wished for.** What is planned lives in this roadmap; the specification and the grammar describe the real state.

## Summary

| Phase | Goal | `TODO.md` priorities | Fixes | Status |
| --- | --- | --- | --- | --- |
| 0 | Design decisions and minimal infrastructure | — | C-30, C-31, C-32, C-33, C-35 | Done |
| 1 | Stabilize the existing core | P-13 (partial) | C-01 to C-09, C-15, C-18, C-34 | Done |
| 2 | Control flow and basic data | P-2, P-3, P-4, P-5, P-6 | C-10, C-11, C-12, C-13, C-14, C-16, C-17, C-19, C-20, C-27 | Partly done: comments, `%`, UTF-8, index assignment, number output, lexical and f-string errors, REPL redeclaration and multi-line input; pending: loops, maps, properties |
| 3 | Functions and a minimal standard library | P-7, P-8 | C-03 (calls and properties), C-04, C-21, C-22, C-23 | Pending; C-21 and C-22 done, C-23 partial |
| 4 | Modules, errors as values and classes | P-9, P-10, P-11, P-13 | C-07, C-08 (complete) | Pending; C-07 and C-08 done |
| 5 | Creative media | P-12 | — | Pending |

## Phase 0 · Design decisions and minimal infrastructure (done)

**Decisions** (record each one in `docs/decisions.md` or in the specification):

1. **Final syntax.** Recommended option: keep the one already implemented by the parser and the grammar (braces, `;`, `fun`, `print` as a statement, `if (cond)`), because it exists and is tested, and rewrite `documentation/specification.md` to match. The alternative (indentation-based blocks and no `;`) forces a rewrite of the scanner and the parser.
2. **Numeric model.** Options: keep only `double` and improve formatting (C-16), or add a 64-bit integer type. For a creative language `double` is usually enough; in that case, decide that `print 3.0` shows `3`.
3. **List and map semantics.** Recommended: shared reference (like Python and JavaScript), because `a[i] = v` on a copy would be surprising and this avoids O(n) copies (C-17).
4. **Truthiness.** Which values are falsy (C-09). Recommended: only `false` and `null`.
5. **Language of messages.** Documentation is now in English; choose a single language for interpreter messages and keep it consistent (C-24).
6. **Comments, operators and reserved words** to be added in phase 2 (`#` or `//`, `%`, `not`, `in`, `break`, `continue`).

**Minimal infrastructure:**

- Obtain Catch2 with `FetchContent` or a submodule (C-30) and fix `Version.hpp.in` (C-32).
- Raise `cmake_minimum_required` to 3.20, use targets instead of `include_directories` and tidy up `config/*.cmake` (C-31).
- Add a `tests/e2e/` directory with a runner (a CTest script) that compares output and exit code (C-33).
- A CI workflow with `debug` and `release` builds, `ctest` and a run with AddressSanitizer and UBSan (C-33).

**Exit criteria:** `git clone` followed by `cmake -S . -B build/debug -DBUILD_TESTS=ON`, `cmake --build build/debug -j 8` and `ctest --test-dir build/debug` works on an unprepared machine; the decisions are written down; the specification and the grammar do not contradict them.

## Phase 1 · Stabilize the existing core (done)

Recommended order (each item with its end-to-end test):

1. Correct `true` and `false` (C-01).
2. Evaluate grouping parentheses (C-03, `GroupingExpr` only).
3. Comparison operators (C-02).
4. Unified truthiness in `if`, `!`, `and`, `or` (C-09).
5. Move `if` and `print` to `statement()` and enable `else if` (C-05); replace the parser's empty `if` statements with explicit "not supported yet" errors (provisional C-04, C-15).
6. Negative indices with range checking and a specific exception (C-18).
7. Unified error hierarchy with a single base class and a single catch point (C-07).
8. Errors with line and column in scanner, parser and interpreter (C-08, partial P-13).
9. Correct exit code, and do not run a program with syntax errors (C-06).
10. Scanner, parser and interpreter tests (C-34).

**Exit criteria:** the five critical problems from the [summary](README.md) have a test and pass; `kroma file.kro` returns 0, 65 or 70 as appropriate; every error message includes `file:line:column`; the debug build produces no warnings except the unused-parameter ones pending phase 3.

## Phase 2 · Control flow and basic data (partly done)

| Order | Feature | Priority | Design notes |
| --- | --- | --- | --- |
| 1 | Comments, `%`, exponents, UTF-8 identifiers | — | C-10, C-11; update the grammar | Done |
| 2 | `while`, `break`, `continue` | P-2 | Loop-exit mechanism: internal exceptions or a per-statement execution result; choose the one that also serves `return` | Partly done: comments, `%`, UTF-8, index assignment, number output, lexical and f-string errors, REPL redeclaration and multi-line input; pending: loops, maps, properties |
| 3 | `for x in <range or list>` | P-3 | Desugar to `while` or traverse natively; lazy ranges (C-19) | Pending; C-21 and C-22 done, C-23 partial |
| 4 | Shared reference for lists (C-17) and `a[i] = v` | P-4 | Rewritten `SetIndexExpr` (C-14) | Pending; C-07 and C-08 done |
| 5 | Dictionaries: `{}` literal and `m[key]` access | P-5 | Decide whether a `{` at the start of a statement is a block or a map; suggestion: a block except in expression position | Pending |
| 6 | Properties `a.b` as sugar for `a["b"]` | P-6 | Implements `GetExpr` and `SetExpr` for maps |
| 7 | Number output (C-16), lexical errors and f-strings (C-12, C-13), redeclaration in the REPL (C-20) | — | |
| 8 | Multi-line REPL | — | C-27; a prerequisite for phase 3 |

**Remaining in this phase:** items 2, 3, 5 and 6 of the table (loops, maps, properties) and lazy ranges.

**Exit criteria:** an example program with loops, lists, maps and f-strings (for example, a multiplication table and a word count) runs as a `.kro` file in `examples/` with output verified in CI.

## Phase 3 · Functions and a minimal standard library

1. Clean up the AST before adding nodes: unify the visitors (C-23), complete and rename `ATSPrinter` (C-22) and repair or remove the headers that do not compile (C-21).
2. `fun` with parameters, `return`, lexical closures and complete calls (`CallExpr`, `FunctionStmt`, `ReturnStmt`) (P-7). Requires a `Callable` type in `Value` and an `Environment` captured by the function.
3. Native functions with a common interface (`NativeFunction`) and the minimal built-ins: `len`, `type`, `to_string`, `to_number`, `assert`, `range` if appropriate (P-8). `print` can remain a statement or become a function depending on the phase 0 decision.
4. Recursion with a depth limit and a clear error ("stack overflow") instead of a process crash.

**Exit criteria:** recursion (factorial, Fibonacci), closures (a counter) and higher-order functions are tested end to end; no `#warning` directives or compiler warnings remain.

## Phase 4 · Modules, errors as values and classes

1. **Modules** (P-9): `import` of `.kro` files with their own namespace, a path relative to the file, cycle detection and caching; the module is exposed as a map of symbols.
2. **Errors as values** (P-10): `fail`, `try`, `is_error`, `panic`, as in the specification. Interpreter errors (C-07) become catchable error values, with the location from C-08.
3. **Classes** (P-11): `class`, constructor, methods, `this`, inheritance with `super`. Builds on maps, properties and closures.
4. Error messages with a code fragment and a column marker (done).
5. **Module resolver with prefixes**: a plain name loads a `.kro` file, `native.<name>` loads a native module and `py.<name>` loads a Python module, so `import py.numpy` fits the same mechanism as any other import.
6. **Native module interface in C++**: a small API to register functions and values under a module name, with conversion helpers for `Value`. It is the base of the Python bridge and lets others write extensions.
7. **Python bridge** (optional, behind `-DKROMA_PYTHON=ON` so the core builds without Python): embeds CPython, imports with `PyImport_ImportModule`, wraps `PyObject*` in an opaque `Value` with reference counting, forwards attribute access and calls, converts numbers, strings, lists, maps and `null` in both directions, wraps Kroma functions as Python callables, passes arrays through the buffer protocol without copying, and turns Python exceptions into Kroma errors located at the Kroma line.

**Exit criteria:** a small library split across several files uses classes and error handling and runs with end-to-end tests; with the bridge enabled, a script imports a Python module (for example `import py.math`) and calls it, and the same script fails with a clear error when the bridge is not built.

## Phase 5 · Creative media

Item P-12 of `TODO.md` (canvas and `loop`) and the modules in the specification (`sound`, `midi`, `device`, `web`, `ml`, `anim`). Before starting, these must be decided:

- Graphics library (SDL, SFML, Raylib or another) and how it is linked (an optional dependency behind a CMake option so the core still builds without it).
- Execution model: `loop` as a frame loop controlled by the interpreter, timing and user input.
- Whether "compile to WebAssembly or a native binary" (specification) remains in scope; it would be a separate project.

**Initial exit criterion:** the specification's canvas example (`canvas(width: 800, height: 600)` and `loop { clear() … circle(…) }`) opens a window and draws at a steady frame rate.

## Cross-cutting work

- **Documentation:** keep `docs/grammar.md` and `docs/specification.md` in sync with the parser and replace `TODO.md` with this roadmap, with a checkbox per task.
- **Quality:** optional `clang-tidy`, and enabling the push and pull request triggers of the CI workflow (it runs with `-Werror` and sanitizers, and only manually for now).
- **Performance:** once the language is complete, measure before optimizing (loops of 10⁷ iterations, recursion, large lists). Possible improvements are resolving variables in the parser (scope indices instead of name lookups), avoiding `Value` copies and, if needed, moving to a bytecode compiler.
- **Examples:** an `examples/` directory with programs that serve as both documentation and end-to-end tests.
- **Versioning:** tag versions when closing each phase (`v0.1.0` on closing phase 1, and so on) and keep a `CHANGELOG.md`.
