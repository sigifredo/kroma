# Kroma current state

Description of the interpreter as it is today. The `C-xx` identifiers refer to [fixes.md](fixes.md).

## Architecture

```
main.cpp
 ├─ ArgumentParser            options (filename, -e, -d, -V, -h)
 ├─ -e or filename → SourceRunner (runSource / runFile)
 └─ no arguments → REPL + ReplController

Scanner / FStringScanner  →  Parser  →  AST (Expr + Stmt)  →  Interpreter
                                                               ├─ Environment (scopes)
                                                               └─ Value (variant)
```

Both `Expr` and `Stmt` implement two visitors: a text one (`ExprVisitor`, `StmtVisitor`, used by `ASTPrinter`) and an evaluation one (`InterpreterVisitor`). AST nodes are header-only classes in `include/expressions` and `include/stmt`. Errors derive from `KromaError` (`ScanError`, `ParseError`, `RuntimeError`, with `FStringError` under `ParseError` and `ValueError` and `IndexError` under `RuntimeError`) and `ErrorFormatter` renders them with the source line.

## Module inventory

| Module | Files | Status |
| --- | --- | --- |
| Tokens | `Token`, `TokenType` | Complete; tokens carry line and column |
| Scanner | `BaseScanner`, `Scanner`, `FStringScanner` | Complete for the current language; errors are collected |
| Parser | `Parser` | Complete expressions; statements `let`, `const`, `print`, `if`, block and expression; unsupported constructs give an error |
| Expression AST | 14 classes | All evaluable except `CallExpr` and `GetExpr`, which raise "not supported yet" |
| Statement AST | 10 classes | `Block`, `Expression`, `If`, `Print` and `Var` run; `Function`, `Class`, `ForEach`, `ForRange` and `Return` compile but raise "not supported yet" and the parser does not build them yet |
| Interpreter | `Interpreter`, `Environment`, `Value` | Complete for the supported subset |
| AST printing | `ASTPrinter` | Every node |
| CLI | `ArgumentParser`, `main`, `SourceRunner`, `ExitCode` | Complete; exit codes follow `sysexits.h` |
| REPL | `REPL`, `ReplController`, `CommandListener` | Multi-line input, `Ctrl+C` and `Ctrl+D` |

## Language features

| Feature | Status | Note |
| --- | --- | --- |
| `let` and `const` | Works | Block scope; redeclaration allowed only in the REPL |
| Numbers, strings, booleans, `null` | Works | Every number is a `double` |
| Arithmetic `+ - * / %` | Works | `+` also concatenates strings; division and modulo by zero are errors |
| Comparisons and equality | Works | Ordering on numbers and strings; lists compare by content |
| `and`, `or`, `!`, grouping | Works | Truthiness: only `false` and `null` are falsy |
| F-strings | Works | `{{` and `}}` escape braces |
| Lists, indexing, `a[i] = v` | Works | Reference semantics, negative indices |
| Ranges `a..b by s` | Works | At most 5,000,000 elements |
| `if` / `else if` / `else` | Works | |
| Comments `#` | Works | |
| `while`, `for`, `break`, `continue` | Missing | "not supported yet" error |
| Functions, `return`, calls | Missing | "not supported yet" error |
| Maps, properties `a.b` | Missing | No map type; `a.b` raises "not supported yet" |
| Classes, modules, error values | Missing | |
| Built-in functions | Missing | No mechanism for native functions |
| Canvas and `loop` | Missing | |

## Tests

123 Catch2 cases cover the scanner, parser, interpreter (through `SourceRunner`), error formatting, `ReplController`, `Value`, `Environment`, `ArgumentParser`, `Token`, `TokenType`, the AST nodes in isolation and `.kro` scripts compared with their expected output, standard error and exit code (`tests/e2e/`). They pass in debug, release (with `-Werror`) and under AddressSanitizer and UBSan.

## Build

- CMake 3.20 or later with C++23. The sources form the `kroma_core` library that `kroma` and `kroma_tests` link; `KROMA_WERROR` and `KROMA_SANITIZE` are options.
- Dependencies: GNU readline (located with `find_library`, with a clear error if missing) and, for the tests, Catch2 v3 from `third_party/Catch2`, an installed copy or a download.
- A CMake object library compiles each public header on its own, so a header that does not include what it uses fails the build.
- `.github/workflows/ci.yml` builds debug, release and ASan; it only runs when started manually. `.clang-format` exists but the repository is not formatted with it wholesale.

## Known limitations

- Lists that contain themselves are never freed (reference counting).
- Ranges are materialized in memory.
- Adding an AST node means touching `ExprVisitor`, `InterpreterVisitor`, `ASTPrinter` and the test visitors (C-23).
