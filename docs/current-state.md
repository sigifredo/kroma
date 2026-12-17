# Kroma current state

Diagnosis of the repository at commit `e7fa861` (`devel` branch). Statements about behavior were verified by running `build/debug/bin/kroma` with one- or two-line scripts; the `C-xx` identifiers refer to [fixes.md](fixes.md). Quoted interpreter output is reproduced verbatim, so some messages appear in Spanish (see C-24).

## Architecture

```
main.cpp
 ├─ ArgumentParser            command-line options (filename, -d, -h)
 ├─ no file → REPL + ReplController
 └─ with file → SourceRunner::runFile

Scanner / FStringScanner  →  Parser  →  AST (Expr + Stmt)  →  Interpreter
                                                               ├─ Environment (scopes)
                                                               └─ Value (variant)
```

Both `Expr` and `Stmt` implement two visitors: a text one (`ExprVisitor`, `StmtVisitor`, used by `ATSPrinter`) and an evaluation one (`InterpreterVisitor`). AST nodes are header-only classes in `include/expressions` and `include/stmt`.

## Module inventory

| Module | Files | Status |
| --- | --- | --- |
| Tokens | `Token`, `TokenType` | Functional; `Token.cpp` is not in CMake and duplicates `IO.cpp` |
| Scanner | `BaseScanner`, `Scanner`, `FStringScanner` | Functional with gaps (no comments, `%`, exponents or UTF-8 identifiers) |
| Parser | `Parser` | Partial: complete expressions; statements only `let`, `const`, `print`, `if`, block and expression |
| Expression AST | 14 classes | 10 evaluable; `Grouping`, `Call`, `Get` return placeholder text and `SetIndex` does not compile |
| Statement AST | 15 classes | 5 functional (`Block`, `Expression`, `If`, `Print`, `Var`); `Return` compiles but its evaluation is empty and the parser never builds it; `Function`, `Class`, `ForEach`, `ForRange` do not compile; `While`, `Break`, `Continue`, `Import`, `Throw` are empty files |
| Interpreter | `Interpreter`, `Environment`, `Value`, `Utils` | Functional for the supported subset |
| AST printing | `ATSPrinter` | Complete for expressions; almost all statements return "[unimplemented]" |
| CLI | `ArgumentParser`, `main`, `SourceRunner` | Functional; exit codes are wrong |
| REPL | `REPL`, `ReplController`, `CommandListener` | Functional, one line at a time |

## Language features

| Feature | Status | Example or note |
| --- | --- | --- |
| `let` and `const` variables | Works | Redeclaring in the same scope fails, also in the REPL |
| Block scope | Works | `{ let a = 2; }` does not alter the outer `a` |
| Numbers, strings, `null` | Works | Every number is a `double` |
| `true` and `false` | Broken | Evaluated as `1` and `0` (C-01) |
| Arithmetic `+ - * /` | Works | `+` also concatenates strings; division by zero is detected |
| Modulo `%`, power, exponents `1e3` | Missing | `%` is "Unknown token" |
| Comparisons `== != < <= > >=` | Broken | Parsed, then rejected by the interpreter (C-02) |
| `and` and `or` | Partial | Accept real booleans only; with `true` they already fail because of C-01 (C-09) |
| Unary `!` and `-` | Partial | `!1` raises an error instead of using truthiness (C-09) |
| Grouping `( )` | Broken | Returns placeholder text (C-03) |
| F-strings | Works | `f"v={1+2}"` yields `v=3`; no `{` escape; line always 1 |
| Lists `[1, 2]` | Works | Printed as `[1, 2]`; nested lists work |
| Ranges `a..b by s` | Works | End-inclusive, ascending and descending, with validations |
| Indexing `a[i]` | Works | Negative indices via modulo; lists only (not strings) |
| Index assignment `a[i] = v` | Missing | "Invalid assignment target" (C-14) |
| `if` / `else` | Partial | Works with braces; `else if` and `if (c) print x;` fail (C-05) |
| `while`, `for`, `break`, `continue` | Missing | The parser consumes `for` and carries on wrongly; `while` is not even recognized |
| Functions, `return`, closures | Missing | `fun` is consumed and the construct is discarded (C-04) |
| Calls `f(x)` | Broken | Parsed, but evaluation returns placeholder text (C-03) |
| Properties `a.b` | Broken | Same as calls |
| Classes, `this`, `super` | Missing | Tokens defined, no parser or interpreter |
| Dictionaries (`map`) | Missing | No literal or type in `Value` |
| Modules / `import` | Missing | Empty file |
| Errors as values, `try`, `fail` | Missing | Only an internal C++ `throw` exists |
| Built-in functions (`len`, `type`…) | Missing | No mechanism for native functions |
| Comments | Missing | `#` is "Unknown token" |
| Canvas and `loop` | Missing | Only in the specification |

## Tests

The suite uses Catch2 v3 and is built with `-DBUILD_TESTS=ON`: 49 cases and 221 assertions, all passing. They cover `ArgumentParser`, `Environment`, `FStringScanner`, `Token`, `TokenType`, `Value`, the `IndexExpr`, `ListExpr` and `RangeExpr` nodes with evaluation, and the `ExpressionStmt`, `ReturnStmt` and `VarStmt` nodes in isolation. There are no tests of `Scanner`, `Parser`, `Interpreter` as a pipeline, `SourceRunner`, error messages or complete `.kro` scripts. Defects C-01 to C-05 would have shown up with any end-to-end test.

## Build

- CMake with `cmake_minimum_required(3.10)` and C++23 set in `config/build.cmake`; the default type is `Debug` with `-Wall -Wextra -pedantic`.
- Dependencies: GNU readline (linked without checking that it exists) and Catch2 v3 in `third_party/Catch2`. That directory is ignored by git and is not a submodule, so a clean clone cannot build the tests.
- A clean debug build produces 24 warnings: 7 from explicit `#warning` directives (`GroupingExpr`, `CallExpr` and `GetExpr`, repeated in each translation unit that includes them, and `Interpreter.cpp`; `SetIndexExpr.hpp` has another one, but it is not included anywhere), 12 from unused parameters (`ATSPrinter` and `*Expr::accept`) and 5 from empty-bodied `if` statements in `Parser.cpp`.
- `include/Version.hpp.in` writes `@PROJECT_VERSION_MAJOR @` with a space, so `PROJECT_VERSION_MAJOR/MINOR/PATCH` are not substituted; only `PROJECT_VERSION` is correct.
- There is no continuous integration, `.clang-format`, sanitizer run or install target.

## Specification, grammar and implementation

| Aspect | `specification.md` | `grammar.md` | Implementation |
| --- | --- | --- | --- |
| Blocks | Braces in the example, "indentation-based" in the overview | Braces | Braces |
| Statement end | No `;` | Mandatory `;` | Mandatory `;` |
| Function | `def` | `fun` | `fun` (no parser) |
| `print` | Function `print(...)` | Statement | Statement |
| `if` | `if cond {` | `if (cond)` | `if (cond)` |
| Constants and variables | `let`, `const` | `let`, `const` | `let`, `const` |
| Ranges `..` and `by` | Only `0..10` in a `for`, no `by` | Yes, with `by` | Implemented |
| Lists, indexing | `list` as a type | No indexing in `call` | Implemented |
| F-strings | Not mentioned | Not mentioned | Implemented |
| CLI | `kroma run`, `build`, `webbuild` | Not applicable | `kroma file.kro`, `-d` |
| `loop`, `fail`, `try`, canvas | Described | Not mentioned | Missing |
| Reserved words | `def`, `loop`, `import`, `from`, `as`, `not`… | `fun`, `class`, `print`… | Tokens for `fun`, `class`, `print`, `by`; missing `loop`, `import`, `from`, `as`, `not`, `break`, `continue`, `in` |

The grammar also fails to reflect what is already implemented: it omits the `a[i]` index, ranges with `by`, f-strings and the list literal as a form of `primary` (it appears as `"[" expression "]"`). `TODO.md` orders 13 priorities, of which only the first (file mode) is complete.
