# Kroma analysis and improvement plan

This directory contains the diagnosis of Kroma's current state, the catalog of detected defects and the roadmap to complete the language. The analysis was done on commit `e7fa861` of the `devel` branch, by reading the source code and running the debug binary (`build/debug/bin/kroma`) and the test suite (`build/debug/bin/kroma_tests`). It includes no code changes.

## Documents

| Document | Contents |
| --- | --- |
| [current-state.md](current-state.md) | Architecture, module inventory, language feature table, test and build status, and a comparison of specification, grammar and implementation |
| [fixes.md](fixes.md) | Defect catalog with identifier, severity, location, reproduction, cause and proposed fix |
| [roadmap.md](roadmap.md) | Phased plan to stabilize the core and add what is missing, with exit criteria and a mapping to `TODO.md` |

## Executive summary

Kroma is a tree-walking interpreter written in C++23 with a scanner, parser, AST and interpreter pipeline, plus a readline-based REPL and a file mode (`kroma file.kro`). Today it runs `let` and `const` declarations, basic arithmetic, strings, f-strings, lists, ranges (`1..10 by 2`), indexing with negative indices, lexically scoped blocks and braced `if`. The 49 existing unit tests pass, but they mostly cover isolated AST nodes: there are no tests of the scanner, the parser or the interpreter as a full pipeline, which is why the most serious defects went unnoticed.

The project is at prototype stage: much of the AST (functions, classes, loops, return, import) exists only as declarations that do not compile or as empty files, and the parser silently discards those constructs.

## The five most serious problems

1. **`true` and `false` are numbers.** `print true;` prints `1` and `if (false) { … }` runs the `then` branch, because the `Value(bool)` constructor is `explicit` and `LiteralExpr(true)` resolves to `Value(int)` (C-01).
2. **The comparison operators do not exist in the interpreter.** `==`, `!=`, `<`, `<=`, `>` and `>=` are parsed but fail with "Unknown binary operator", so no useful condition works (C-02).
3. **Grouped expressions and calls return placeholder text.** `print (1+2);` prints `visitor.visitGroupingExpr(*this)`, and `CallExpr` and `GetExpr` do the same (C-03).
4. **The parser ignores `fun`, `class`, `for` and `return`, and rejects `else if`.** Those keywords are consumed and the construct is left unparsed, which causes cascades of errors (C-04, C-05).
5. **Inconsistent error handling.** Depending on the exception type, an error either aborts the program or is printed and execution continues; file mode always exits with code 0 even with parse or runtime errors, and parse errors carry no line number (C-06, C-07, C-08).

## Pending design decisions

Three things must be decided before implementing the roadmap, because they constrain everything else:

1. **Final syntax.** `documentation/specification.md` describes one syntax (indentation-based blocks, `def`, `print(...)`, no `;`, `kroma run`) different from the one implemented by the parser and `documentation/grammar.md` (braces, `fun`, `print` as a statement, mandatory `;`, `if (cond)`).
2. **Numeric model.** Every number is a `double` today; ranges and indexing already try to "look like integers". It must be decided whether real integers will exist and how decimals are printed.
3. **List semantics.** Lists are copied by value on assignment; before implementing `a[i] = v`, a choice must be made between value and reference semantics.
