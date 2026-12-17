# Defect catalog

Defects and technical debt detected at commit `e7fa861`. Each entry gives its severity, location, how to reproduce it with `build/debug/bin/kroma file.kro`, the cause and the proposed fix. None of them is implemented. Quoted interpreter output is reproduced verbatim, so some messages appear in Spanish (see C-24).

Severities: **critical** (wrong results in simple programs, or blocks other features), **high** (visible error or real risk), **medium** (limitation or hard-to-maintain code), **low** (cleanup).

## Summary

| ID | Component | Severity | Title |
| --- | --- | --- | --- |
| C-01 | Values / parser | Critical | `true` and `false` evaluate as `1` and `0` |
| C-02 | Interpreter | Critical | Comparisons not implemented |
| C-03 | AST / interpreter | Critical | Grouping, call and property access return placeholder text |
| C-04 | Parser | Critical | `fun`, `class`, `for` and `return` are consumed without building anything |
| C-05 | Parser | High | `else if` and brace-less `if` with `print` or `let` fail |
| C-06 | CLI / execution | High | Exit code 0 and partial execution after errors |
| C-07 | Errors | High | Inconsistent exception hierarchy |
| C-08 | Errors | High | Errors without line or column |
| C-09 | Interpreter | High | Inconsistent truthiness (`!`, `and`, `or` versus `if`) |
| C-10 | Scanner | Medium | No comments, `%` or exponent notation |
| C-11 | Scanner | Medium | UTF-8 identifiers and signed `char` |
| C-12 | Scanner | Medium | Lexical errors printed and discarded |
| C-13 | F-strings | Medium | Leftover tokens ignored, fixed line, no brace escape |
| C-14 | Parser / AST | High | Assignment only to variables; `SetIndexExpr` does not compile |
| C-15 | Parser | Low | Reference to `std::vector<Token>` and empty-bodied `if` |
| C-16 | Values | Medium | Number formatting with `std::to_string` |
| C-17 | Values | Medium | List copies on every access |
| C-18 | Interpreter | Medium | Out-of-range negative indices wrap around |
| C-19 | Interpreter | Medium | Large ranges with no sensible memory limit |
| C-20 | Environment / REPL | Medium | A variable cannot be redeclared in the REPL |
| C-21 | AST | High | Headers that do not compile and empty files |
| C-22 | AST printing | Medium | Incomplete `ATSPrinter` and `-d` without a tree |
| C-23 | Visitors | Medium | Four places to touch for each new node |
| C-24 | Errors | Low | Messages in two languages and inconsistent prefixes |
| C-25 | Headers | Low | `ParseError.hpp` and `RuntimeError.hpp` are not self-contained |
| C-26 | Dead code | Low | Duplicates and unused members |
| C-27 | REPL | High | No multi-line input |
| C-28 | REPL | Medium | Unsafe `SIGINT` handler |
| C-29 | CLI | Medium | `ArgumentParser` terminates the process and lacks options |
| C-30 | Build | High | Catch2 is not obtained in a clean clone |
| C-31 | Build | Medium | CMake: minimum version, macOS compiler, readline and test list |
| C-32 | Build | Low | `Version.hpp.in` does not substitute major, minor or patch |
| C-33 | Infrastructure | Medium | No CI, automatic formatting, sanitizers or end-to-end tests |
| C-34 | Tests | High | No coverage of scanner, parser, interpreter or errors |
| C-35 | Documentation | High | Specification, grammar and implementation contradict each other |
| C-36 | Documentation | Medium | Outdated grammar and `TODO.md` |

## Values, parser and interpreter

### C-01 · `true` and `false` evaluate as `1` and `0` (critical)

- **Location:** `src/Parser.cpp:221-224`, `include/Value.hpp:21-26`.
- **Reproduction:** `print true;` prints `1`; `if (false) { print "then"; } else { print "else"; }` prints `then`; `let t = true; print t;` prints `1`.
- **Cause:** `Value(const bool&)` is `explicit`, so `std::make_unique<LiteralExpr>(false)` implicitly converts `bool` to `int` and uses `Value(const int&)`. The value ends up as a number and `isTrue` always treats it as true.
- **Proposed fix:** build `LiteralExpr(Value(true))` explicitly and, better, remove the constructor ambiguity (make the numeric constructors explicit or add a `Value::boolean` factory). Add an end-to-end test that prints both literals and walks the branches of an `if`.

### C-02 · Comparisons not implemented (critical)

- **Location:** `src/Interpreter.cpp:76-114` (`visitBinaryExpr`, `default` case).
- **Reproduction:** `print 1 == 1;`, `print 2 < 3;` and `print 1 > 0;` fail with `[Runtime Error] Unknown binary operator.`.
- **Cause:** the parser generates `BinaryExpr` for `== != < <= > >=`, but the `switch` only handles `+ - * /`.
- **Proposed fix:** add the six operators. Structural equality for any pair of types (`Value::operator==` already exists; decide whether `1 == true` is false); ordering only for number with number and string with string, with a clear error otherwise. Cover with table-driven tests.

### C-03 · Grouping, call and property access return placeholder text (critical)

- **Location:** `include/expressions/GroupingExpr.hpp:99-100`, `CallExpr.hpp:157-158`, `GetExpr.hpp:118-119`; `include/InterpreterVisitor.hpp` does not declare `visitGroupingExpr`, `visitCallExpr` or `visitGetExpr`.
- **Reproduction:** `print (1+2);` prints `visitor.visitGroupingExpr(*this)`. Any parenthesized expression, such as `(a + b) * c`, produces garbage or a type error.
- **Cause:** the evaluation `accept` methods return a literal string and carry a `#warning` as a reminder.
- **Proposed fix:** declare the three methods in `InterpreterVisitor`, implement them in `Interpreter` (grouping evaluates its subexpression; call and property depend on C-04 and on the functions phase) and remove the `#warning` directives. Grouping should be fixed first, because it is trivial and unblocks arithmetic with parentheses.

### C-04 · `fun`, `class`, `for` and `return` are consumed without building anything (critical)

- **Location:** `src/Parser.cpp:331-334` (`declaration`) and `src/Parser.cpp:383-388` (`statement`).
- **Reproduction:** `fun f() {}` produces `Expect ';' after expression.`; `while (true) {}` produces `Expected expression.` (`while` does not even have a branch).
- **Cause:** `if (match({TokenType::FUN})) ;` consumes the token and continues with the normal flow, as if the following code were an expression. The `forStatement`, `returnStatement`, `funDeclaration` and `classDeclaration` methods are commented out.
- **Proposed fix:** until each construct is implemented, throw an explicit `ParseError` ("`fun` is not supported yet", with the line) instead of consuming the token. Then implement each one following the roadmap, removing the corresponding empty `if`.

### C-05 · `else if` and brace-less `if` with `print` or `let` fail (high)

- **Location:** `src/Parser.cpp:321-344` and `src/Parser.cpp:379-391`.
- **Reproduction:** `if (false) { print 1; } else if (true) { print 2; }` produces `Expect ';' after expression.` and `Expected expression.`; `let a = 1; if (a) print a;` produces `Expected expression.`.
- **Cause:** `ifStatement`, `printStatement` and `varDeclaration` are only reachable from `declaration()`. The branches of an `if` are parsed with `statement()`, which does not know `if` (it has an empty `if`) or `print`.
- **Proposed fix:** move `if`, `print` and the future control statements into `statement()`, leaving only declarations (`let`, `const`, `fun`, `class`) in `declaration()`. Decide whether `let` may appear as the body of a brace-less `if` (in the current grammar, it may not).

### C-06 · Exit code 0 and partial execution after errors (high)

- **Location:** `src/SourceRunner.cpp:16-37`, `src/Interpreter.cpp:48-61`, `src/Parser.cpp:338-343`.
- **Reproduction:** a file containing `let a = 1` (no `;`) prints the parse error and exits with code 0; a file with a parse error on line 2 and valid `print` statements afterwards runs the valid statements.
- **Cause:** `Parser::declaration` prints the error, synchronizes and returns `nullptr`; `runSource` always returns 0 and `Interpreter::interpret` catches each `RuntimeError` per statement and carries on.
- **Proposed fix:** have the parser accumulate errors and make `runSource` execute nothing if there were any (exit code 65, the `sysexits` convention); make a runtime error in file mode stop the program with code 70, while the REPL keeps its continue-on-error behavior. Make `SourceRunner` the only component responsible for reporting and for translating errors into exit codes.

### C-07 · Inconsistent exception hierarchy (high)

- **Location:** `include/errors/*.hpp`, `include/Utils.hpp:23-26`, `src/Interpreter.cpp:56`, `include/Value.hpp` (`asBool`, `asNumber`).
- **Reproduction:** `print "a" * 2;` prints `Operands must be numbers.` and exits with code 1 (`std::runtime_error`); `print !1;` exits with `[ValueError] Value is not a boolean` and code 1; `print f"{x";` exits with `[FStringError]` and code 1; `print 1 / 0;` only prints the error and continues (`RuntimeError`).
- **Cause:** `ValueError`, `FStringError`, `ParseError` and `RuntimeError` derive separately from `std::runtime_error`, and the interpreter only catches `RuntimeError`.
- **Proposed fix:** a `KromaError` base class with a kind (lexical, syntax, runtime), a message and a location; `ValueError` and the operand errors become `RuntimeError` carrying the token's location. A single catch point in `SourceRunner` and `ReplController`.

### C-08 · Errors without line or column (high)

- **Location:** `src/Parser.cpp:255` and `src/Parser.cpp:421-426` (`primary`, `consume`), `src/Interpreter.cpp` (every `throw`), `include/Token.hpp` (only stores `line_`).
- **Reproduction:** `let a = 1` produces `[Parse Error] Expect ';' after variable declaration.` with no location; only "Invalid assignment target." includes `[line N]`.
- **Cause:** `consume` and `primary` throw `ParseError(message)` without a token; the interpreter does not have the operator token at hand; `Token` stores neither a column nor an offset.
- **Proposed fix:** add a column (and length) to `Token`; make `consume` and `primary` use `error(peek(), …)`; pass the operator token to the interpreter's `throw` sites; print `file:line:column: message` and, if feasible, the source line with a marker. Covers priority 13 of `TODO.md`.

### C-09 · Inconsistent truthiness (high)

- **Location:** `src/Interpreter.cpp:176-196` and `src/Interpreter.cpp:302-303` (use `asBool`), `src/Interpreter.cpp:388-397` (`isTrue`).
- **Reproduction:** `print true and 1;` and `print !1;` raise `Value is not a boolean`, while `if (0)` enters the `then` branch. Also, `and` and `or` return the operand (Python style), but only if the left one is a boolean.
- **Cause:** `if` uses `isTrue` (everything is truthy except `null` and `false`), while the logical operators and `!` require a strict boolean.
- **Proposed fix:** a single truthiness function on `Value` (`isTruthy`) used by `if`, `while`, `!`, `and` and `or`. Document the rule (proposal: `false` and `null` are falsy; optionally also `0`, `""` and `[]`).

### C-16 · Number formatting with `std::to_string` (medium)

- **Location:** `src/Value.cpp:59-70`.
- **Reproduction:** `print 0.0000001;` prints `0`; `print 1.0 / 3;` prints `0.333333`; a very large number is printed with all its digits.
- **Cause:** `std::to_string(double)` uses six fixed decimals and the trailing-zero trimming is manual.
- **Proposed fix:** `std::to_chars` (the shortest representation that round-trips to the same `double`) or `%.15g`; show integers without a decimal part. It should be decided together with the numeric model (integer and float) in phase 0.

### C-17 · List copies on every access (medium)

- **Location:** `include/Value.hpp:36` (`const std::vector<Value> asList() const` returns by value), `src/Environment.cpp:60-67` (`get` returns a copy), `src/Interpreter.cpp:128-162`.
- **Reproduction:** `a[i]` copies the whole list; a loop over a list of `n` elements costs O(n²). `let m = l;` copies the list (value semantics, which may not be the desired ones).
- **Cause:** `asList` returns a copy and `Value` stores the vector directly.
- **Proposed fix:** return `const std::vector<Value>&`; then choose between value and reference semantics (for example `std::shared_ptr<std::vector<Value>>`). It is a prerequisite for `a[i] = v`, dictionaries and objects.

### C-18 · Out-of-range negative indices wrap around (medium)

- **Location:** `src/Interpreter.cpp:149-153`.
- **Reproduction:** `print [1,2,3][-4];` prints `3` and `print [1,2,3][-7];` prints `3`.
- **Cause:** a negative index is reduced with a modulo instead of adding `n` and checking the range.
- **Proposed fix:** `idx += n` if negative, and raise an error if it is still outside `[0, n)`. Include the index and the length in the message and create the specific exception requested by the `#warning` at `Interpreter.cpp:157`. Add boundary tests to `tests/src/indexexpr.cpp`.

### C-19 · Large ranges with no sensible memory limit (medium)

- **Location:** `src/Interpreter.cpp:243-258`.
- **Reproduction:** `print 1..40000000;` reserves tens of millions of `Value` objects (about 40 bytes each, over 1 GB in this case) and, with a 3 GB memory limit, ends in `std::bad_alloc`.
- **Cause:** the limit is 5·10⁷ elements and the range is always materialized as a list; moreover, the `x += step` accumulation drags floating-point error in fractional ranges.
- **Proposed fix:** lower the limit or, better, represent the range lazily (start, end, step) and materialize it only when indexing or printing; the roadmap's `for` loop traverses it without creating the list. Compute each element as `start + i * step`.

### C-20 · A variable cannot be redeclared in the REPL (medium)

- **Location:** `src/Environment.cpp:47-55`.
- **Reproduction:** in the REPL, `let a = 1;` followed by `let a = 2;` produces `Variable 'a' ya ha sido declarada en este scope.`.
- **Cause:** `define` rejects duplicates in the same scope, including the REPL's global one.
- **Proposed fix:** keep the error in files and allow redeclaration in the REPL's global scope (a flag in `Environment` or in `ReplController`).

## Scanner and f-strings

### C-10 · No comments, `%` or exponent notation (medium)

- **Location:** `src/Scanner.cpp:128-179`, `src/TokenType.cpp`.
- **Reproduction:** `# note` and `print 10 % 3;` produce `Unknown token`; `print 1e3;` fails with `Se esperaba ';'`.
- **Proposed fix:** line comments with `#` or `//` (depending on the syntax decision) and block comments; `%`, `+=`, `-=` tokens, etc. if accepted; exponents in `scanNumber`; `_` digit separators if desired.

### C-11 · UTF-8 identifiers and signed `char` (medium)

- **Location:** `src/Scanner.cpp:27, 132, 145, 157`.
- **Reproduction:** `let año = 1;` produces `Unknown token` for each byte of the character.
- **Cause:** `std::isalnum`, `std::isdigit` and `std::isspace` receive a signed `char`; negative values are undefined behavior. Identifiers are limited to ASCII.
- **Proposed fix:** cast to `unsigned char` before calling `<cctype>` and decide whether identifiers admit UTF-8 bytes (`>= 0x80`) or Unicode letters. Strings already preserve UTF-8 correctly.

### C-12 · Lexical errors printed and discarded (medium)

- **Location:** `src/Scanner.cpp:83, 109, 115, 125, 178`.
- **Reproduction:** `print "abc;` prints `Unterminated string` from the scanner and then a secondary parse error.
- **Cause:** the scanner writes to `std::cerr`, returns the partial token stream and does not inform the caller.
- **Proposed fix:** create an error token or throw a lexical error with a location, collect them and present them through the same channel as the other errors (see C-07 and C-08).

### C-13 · F-strings: leftover tokens, fixed line and no brace escape (medium)

- **Location:** `src/Parser.cpp:164-190`, `src/FStringScanner.cpp`.
- **Reproduction:** `print f"{1 2}";` prints `1` without an error; the lines of the inner tokens are always 1; there is no way to write a literal `{`.
- **Cause:** the sub-parser calls `expression()` and does not check that it consumed all the tokens; `FStringScanner` and `Scanner` start at line 1; there is no `{{`.
- **Proposed fix:** require end of input after the expression, propagate the f-string's starting line, accept `{{` and `}}`, and turn `FStringError` into a syntax error with a location. Also review quotes inside the expression (`f"{d["a"]}"` is not possible today because the string ends at the first quote).

### C-15 · Reference to `std::vector<Token>` and empty-bodied `if` (low)

- **Location:** `include/Parser.hpp:25`, `src/Parser.cpp:331-334, 383-388`.
- **Cause:** `Parser` stores `const std::vector<Token>&`; if the vector is destroyed before the parser, the reference dangles. The empty `if (match(...)) ;` statements generate five `-Wempty-body` warnings.
- **Proposed fix:** store the vector by value or as a `std::span`, and remove the empty `if` statements together with C-04.

## Parser and AST

### C-14 · Assignment only to variables; `SetIndexExpr` does not compile (high)

- **Location:** `src/Parser.cpp:48-66`, `include/expressions/SetIndexExpr.hpp:33-38`.
- **Reproduction:** `let b = [1,2]; b[0] = 3;` produces `Invalid assignment target.`.
- **Cause:** `assignment()` only accepts `VariableExpr` as a target. `SetIndexExpr` uses a multi-character literal (`'visitor.visit(*this)'`), has the `target()` and `index()` accessors swapped and is not in any visitor.
- **Proposed fix:** rewrite `SetIndexExpr`, add it to `ExprVisitor`, `InterpreterVisitor` and `ATSPrinter`, and generate it in `assignment()` when the target is an `IndexExpr`. Depends on C-17. The same structure later serves for `SetExpr` (properties).

### C-21 · Headers that do not compile and empty files (high)

- **Location:** `include/stmt/FunctionStmt.hpp`, `ClassStmt.hpp`, `ForEachStmt.hpp`, `ForRangeStmt.hpp`, `include/expressions/SetIndexExpr.hpp`; empty: `WhileStmt.hpp`, `BreakStmt.hpp`, `ContinueStmt.hpp`, `ImportStmt.hpp`, `ThrowStmt.hpp`.
- **Cause:** errors such as `isOperator = false` without a type, `unique_ptr` without `std::`, `override` on an out-of-class definition, `visitor.visitForEachStmt()` without an argument, private constructors (a `class` without `public:`), a `modifiers()` definition whose return type differs from its declaration, and missing `;` or `<ranges>`. They go unnoticed today because nobody includes them.
- **Proposed fix:** complete each node when its feature is implemented (see the roadmap); meanwhile, add a test that includes every header to detect breakage, or move them out of `include/` until they are ready.

### C-22 · Incomplete `ATSPrinter` and `-d` without a tree (medium)

- **Location:** `src/ATSPrinter.cpp:150-199`, `include/ATSPrinter.hpp`, `src/SourceRunner.cpp:31-34`.
- **Reproduction:** `kroma -d file.kro` prints the tokens (as type numbers) but not the tree; in the REPL, an `if` or a block prints `[unimplemented]`.
- **Proposed fix:** implement the remaining `visit*Stmt` methods, print token types by name (today `Token::toString` shows the `enum`'s integer), and call the printer from `SourceRunner`. Rename `ATSPrinter` to `ASTPrinter` (the current name is a typo of "AST").

### C-23 · Four places to touch for each new node (medium)

- **Location:** `ExprVisitor`, `StmtVisitor`, `InterpreterVisitor`, `ATSPrinter`, `Interpreter`, plus `tests/include/Test*Visitor.hpp`.
- **Cause:** each node has two `accept` methods (text and evaluation) and the visitors are declared separately; `StmtVisitor` mixes `const` and non-`const` methods and the `Stmt` ones return no value.
- **Proposed fix:** unify into a single visitor template (`Visitor<R>`) or, for a tree-walking interpreter of this size, a single visitor with a generic return type; make `const` consistent. It is best done before adding the ~10 pending nodes.

## Errors, headers and dead code

### C-24 · Messages in two languages and inconsistent prefixes (low)

- **Location:** `include/errors/*.hpp`, `src/Interpreter.cpp`, `src/Parser.cpp`.
- **Cause:** Spanish and English are mixed within the same program; `ValueError` produces `[ValueError]` in `what()` and `[Value Error]` in `message()`.
- **Proposed fix:** choose a language (a phase 0 decision; the project documentation is now in English, so English messages are the natural choice) and centralize the texts in a single error base class (C-07).

### C-25 · `ParseError.hpp` and `RuntimeError.hpp` are not self-contained (low)

- **Location:** `include/errors/ParseError.hpp`, `include/errors/RuntimeError.hpp`.
- **Cause:** they use `std::runtime_error`, `std::string` and `std::cerr` without including `<stdexcept>`, `<string>` or `<iostream>`; they compile only because of include order.
- **Proposed fix:** add the includes and a test that compiles each header in isolation.

### C-26 · Duplicates and unused members (low)

- **Location:** `src/Token.cpp` and `src/IO.cpp` (both define `operator<<(ostream&, const Token&)`; only `IO.cpp` is in CMake), `FStringScanner::tokens`, `ReplController::error`, `report` and `hadError_`, `Scanner` with a `std::list<Token>` that is copied to a `vector`, `Interpreter::printVariables`.
- **Proposed fix:** keep one definition of the operator, remove the unused members and use `std::vector` in the scanner.

## CLI and REPL

### C-27 · The REPL does not accept multi-line input (high)

- **Location:** `src/REPL.cpp:40-78`, `src/ReplController.cpp:14-58`.
- **Reproduction:** typing `{` and pressing Enter produces `Se esperaba '}' para cerrar el bloque.`; a block, function or class cannot be defined across several lines.
- **Cause:** each line is scanned, parsed and executed separately.
- **Proposed fix:** accumulate lines while the parser reports "incomplete input" (unclosed braces or parentheses, open string) and show a continuation prompt (`... `). Essential before functions and classes.

### C-28 · Unsafe `SIGINT` handler (medium)

- **Location:** `src/REPL.cpp:13-22`.
- **Cause:** the handler uses `std::cout` and readline functions, which are not safe in a signal handler; `interrupted` is a global variable with external linkage; `exit` and `quit` are hard-coded in the REPL and are not part of the language.
- **Proposed fix:** use readline's signal handling (`rl_catch_signals`) or a `volatile sig_atomic_t` flag and act outside the handler; let `Ctrl+C` cancel the current line and `Ctrl+D` exit.

### C-29 · `ArgumentParser` terminates the process and lacks options (medium)

- **Location:** `src/ArgumentParser.cpp:99-114`, `src/main.cpp`.
- **Reproduction:** `kroma --version` is interpreted as a file name (`Cannot open file: --version`); `kroma a b` prints the help and fails; there is no `-e` to run a snippet, and no `--` separator.
- **Cause:** `parse` calls `std::exit(0)` if help was requested (it cannot be tested without ending the process); there is no version option; positional detection uses `names[0][0] != '-'`.
- **Proposed fix:** make `parse` return a result instead of exiting; add `--version`, `-e/--eval` and the `run` subcommand if the specification is kept (see C-35).

## Build, infrastructure and tests

### C-30 · Catch2 is not obtained in a clean clone (high)

- **Location:** `.gitignore` (excludes `third_party/`), `config/tests.cmake`.
- **Cause:** `third_party/Catch2` exists only on the author's machine and is not declared as a submodule; `-DBUILD_TESTS=ON` fails on any other machine.
- **Proposed fix:** use `FetchContent` with a pinned Catch2 v3 version (or a git submodule) and stop ignoring `third_party/` if the submodule route is chosen.

### C-31 · CMake: minimum version, macOS compiler, readline and test list (medium)

- **Location:** `CMakeLists.txt:1`, `config/build.cmake`, `config/mac.cmake`, `config/tests.cmake`.
- **Cause:** `cmake_minimum_required(3.10)` is insufficient for `CMAKE_CXX_STANDARD 23` (3.20 is needed); `config/mac.cmake` sets the compiler after `project()`, so it has no effect; `readline` is linked with no `find_package` or check (on macOS it requires Homebrew paths); `include_directories` is global; `CMAKE_CXX_FLAGS_DEBUG` is overwritten and discards user options; tests are listed by hand in `config/tests.cmake`, and a new file is not built if it is forgotten.
- **Proposed fix:** raise the minimum version, use `target_include_directories` and `target_compile_features(cxx_std_23)`, look for readline with `find_library`/`find_package` and fail with a clear message, remove or move the macOS configuration before `project()`, and use `file(GLOB_RECURSE … CONFIGURE_DEPENDS)` for the tests.

### C-32 · `Version.hpp.in` does not substitute major, minor or patch (low)

- **Location:** `include/Version.hpp.in:6-8`.
- **Reproduction:** `build/debug/include/Version.hpp` literally contains `@PROJECT_VERSION_MAJOR @`.
- **Proposed fix:** remove the space before the closing at-sign.

### C-33 · No CI, automatic formatting, sanitizers or end-to-end tests (medium)

- **Proposed fix:** a GitHub Actions workflow that builds in `debug` and `release`, runs `ctest` and a variant with `-fsanitize=address,undefined`; a `.clang-format` consistent with the current style; and a `tests/e2e/` directory with pairs of `program.kro` and `program.out` (expected output and exit code) run by CTest.

### C-34 · No coverage of scanner, parser, interpreter or errors (high)

- **State:** 49 cases and 221 assertions, all passing; none exercises the parser or the complete pipeline.
- **Proposed fix:** scanner tests (all tokens, strings, escapes, numbers, errors), parser tests (precedence, associativity, recovery, errors with a location), interpreter tests (every operator and every error kind) and an end-to-end set (C-33). Each fix in this catalog must arrive with its regression test.

## Documentation

### C-35 · Specification, grammar and implementation contradict each other (high)

- **Location:** `documentation/specification.md`, `documentation/grammar.md`.
- **Cause:** see the comparison table in [current-state.md](current-state.md). Without a reference syntax, it is impossible to decide what is a defect and what is a feature.
- **Proposed fix:** decide the syntax (phase 0 of the [roadmap](roadmap.md)) and rewrite both documents so they describe what the interpreter does, marking what is planned in a separate section.

### C-36 · Outdated grammar and `TODO.md` (medium)

- **Cause:** the grammar omits indexing, `by`, f-strings and multi-element lists, and `TODO.md` mixes tasks of very different granularity (priority 7 spans functions, closures and calls) without exit criteria.
- **Proposed fix:** derive `TODO.md` from the roadmap, with verifiable criteria, and consolidate `documentation/` into `docs/`.
