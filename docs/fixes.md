# Defect catalog

Defects and technical debt detected at commit `e7fa861`. Each entry gives its status, severity, location, how it was reproduced, the cause and the fix. The location, reproduction and cause describe the code as it was when the defect was found; the status line says what the code does now. Quoted interpreter output is reproduced verbatim, so some messages appear in Spanish.

Severities: **critical** (wrong results in simple programs, or blocks other features), **high** (visible error or real risk), **medium** (limitation or hard-to-maintain code), **low** (cleanup).

## Summary

| ID | Component | Severity | Title | Status |
| --- | --- | --- | --- | --- |
| C-01 | Values / parser | Critical | `true` and `false` evaluate as `1` and `0` | Fixed |
| C-02 | Interpreter | Critical | Comparisons not implemented | Fixed |
| C-03 | AST / interpreter | Critical | Grouping, call and property access return placeholder text | Partial |
| C-04 | Parser | Critical | `fun`, `class`, `for` and `return` are consumed without building anything | Mitigated |
| C-05 | Parser | High | `else if` and brace-less `if` with `print` or `let` fail | Fixed |
| C-06 | CLI / execution | High | Exit code 0 and partial execution after errors | Fixed |
| C-07 | Errors | High | Inconsistent exception hierarchy | Fixed |
| C-08 | Errors | High | Errors without line or column | Fixed |
| C-09 | Interpreter | High | Inconsistent truthiness (`!`, `and`, `or` versus `if`) | Fixed |
| C-10 | Scanner | Medium | No comments, `%` or exponent notation | Fixed |
| C-11 | Scanner | Medium | UTF-8 identifiers and signed `char` | Fixed |
| C-12 | Scanner | Medium | Lexical errors printed and discarded | Fixed |
| C-13 | F-strings | Medium | Leftover tokens ignored, fixed line, no brace escape | Fixed |
| C-14 | Parser / AST | High | Assignment only to variables; `SetIndexExpr` does not compile | Fixed |
| C-15 | Parser | Low | Reference to `std::vector<Token>` and empty-bodied `if` | Fixed |
| C-16 | Values | Medium | Number formatting with `std::to_string` | Fixed |
| C-17 | Values | Medium | List copies on every access | Fixed |
| C-18 | Interpreter | Medium | Out-of-range negative indices wrap around | Fixed |
| C-19 | Interpreter | Medium | Large ranges with no sensible memory limit | Fixed |
| C-20 | Environment / REPL | Medium | A variable cannot be redeclared in the REPL | Fixed |
| C-21 | AST | High | Headers that do not compile and empty files | Fixed |
| C-22 | AST printing | Medium | Incomplete `ATSPrinter` and `-d` without a tree | Fixed |
| C-23 | Visitors | Medium | Four places to touch for each new node | Partial |
| C-24 | Errors | Low | Messages in two languages and inconsistent prefixes | Fixed |
| C-25 | Headers | Low | `ParseError.hpp` and `RuntimeError.hpp` are not self-contained | Fixed |
| C-26 | Dead code | Low | Duplicates and unused members | Fixed |
| C-27 | REPL | High | No multi-line input | Fixed |
| C-28 | REPL | Medium | Unsafe `SIGINT` handler | Fixed |
| C-29 | CLI | Medium | `ArgumentParser` terminates the process and lacks options | Fixed |
| C-30 | Build | High | Catch2 is not obtained in a clean clone | Fixed |
| C-31 | Build | Medium | CMake: minimum version, macOS compiler, readline and test list | Fixed |
| C-32 | Build | Low | `Version.hpp.in` does not substitute major, minor or patch | Fixed |
| C-33 | Infrastructure | Medium | No CI, automatic formatting, sanitizers or end-to-end tests | Fixed |
| C-34 | Tests | High | No coverage of scanner, parser, interpreter or errors | Fixed |
| C-35 | Documentation | High | Specification, grammar and implementation contradict each other | Fixed |
| C-36 | Documentation | Medium | Outdated grammar and `TODO.md` | Fixed |

## Values, parser and interpreter

### C-01 · `true` and `false` evaluate as `1` and `0` (critical)

**Status:** Fixed. The parser builds `Value(true)` and `Value(false)`.

- **Location:** `src/Parser.cpp:221-224`, `include/Value.hpp:21-26`.
- **Reproduction:** `print true;` prints `1`; `if (false) { print "then"; } else { print "else"; }` prints `then`; `let t = true; print t;` prints `1`.
- **Cause:** `Value(const bool&)` is `explicit`, so `std::make_unique<LiteralExpr>(false)` implicitly converts `bool` to `int` and uses `Value(const int&)`. The value ends up as a number and `isTrue` always treats it as true.
- **Proposed fix:** build `LiteralExpr(Value(true))` explicitly and, better, remove the constructor ambiguity (make the numeric constructors explicit or add a `Value::boolean` factory). Add an end-to-end test that prints both literals and walks the branches of an `if`.

### C-02 · Comparisons not implemented (critical)

**Status:** Fixed. `== != < <= > >=` are evaluated; ordering works on two numbers or two strings.

- **Location:** `src/Interpreter.cpp:76-114` (`visitBinaryExpr`, `default` case).
- **Reproduction:** `print 1 == 1;`, `print 2 < 3;` and `print 1 > 0;` fail with `[Runtime Error] Unknown binary operator.`.
- **Cause:** the parser generates `BinaryExpr` for `== != < <= > >=`, but the `switch` only handles `+ - * /`.
- **Proposed fix:** add the six operators. Structural equality for any pair of types (`Value::operator==` already exists; decide whether `1 == true` is false); ordering only for number with number and string with string, with a clear error otherwise. Cover with table-driven tests.

### C-03 · Grouping, call and property access return placeholder text (critical)

**Status:** Fixed for grouping. Calls and property access raise "not supported yet" until functions and maps exist (roadmap phases 2 and 3).

- **Location:** `include/expressions/GroupingExpr.hpp:99-100`, `CallExpr.hpp:157-158`, `GetExpr.hpp:118-119`; `include/InterpreterVisitor.hpp` does not declare `visitGroupingExpr`, `visitCallExpr` or `visitGetExpr`.
- **Reproduction:** `print (1+2);` prints `visitor.visitGroupingExpr(*this)`. Any parenthesized expression, such as `(a + b) * c`, produces garbage or a type error.
- **Cause:** the evaluation `accept` methods return a literal string and carry a `#warning` as a reminder.
- **Proposed fix:** declare the three methods in `InterpreterVisitor`, implement them in `Interpreter` (grouping evaluates its subexpression; call and property depend on C-04 and on the functions phase) and remove the `#warning` directives. Grouping should be fixed first, because it is trivial and unblocks arithmetic with parentheses.

### C-04 · `fun`, `class`, `for` and `return` are consumed without building anything (critical)

**Status:** Mitigated. `fun`, `class`, `while`, `for`, `return`, `break` and `continue` give one explicit error and the whole construct is skipped. Implementing them is roadmap work.

- **Location:** `src/Parser.cpp:331-334` (`declaration`) and `src/Parser.cpp:383-388` (`statement`).
- **Reproduction:** `fun f() {}` produces `Expect ';' after expression.`; `while (true) {}` produces `Expected expression.` (`while` does not even have a branch).
- **Cause:** `if (match({TokenType::FUN})) ;` consumes the token and continues with the normal flow, as if the following code were an expression. The `forStatement`, `returnStatement`, `funDeclaration` and `classDeclaration` methods are commented out.
- **Proposed fix:** until each construct is implemented, throw an explicit `ParseError` ("`fun` is not supported yet", with the line) instead of consuming the token. Then implement each one following the roadmap, removing the corresponding empty `if`.

### C-05 · `else if` and brace-less `if` with `print` or `let` fail (high)

**Status:** Fixed. `if` and `print` live in `statement()`, so `else if` and brace-less bodies work; `let` and `const` as an unbraced body is an error.

- **Location:** `src/Parser.cpp:321-344` and `src/Parser.cpp:379-391`.
- **Reproduction:** `if (false) { print 1; } else if (true) { print 2; }` produces `Expect ';' after expression.` and `Expected expression.`; `let a = 1; if (a) print a;` produces `Expected expression.`.
- **Cause:** `ifStatement`, `printStatement` and `varDeclaration` are only reachable from `declaration()`. The branches of an `if` are parsed with `statement()`, which does not know `if` (it has an empty `if`) or `print`.
- **Proposed fix:** move `if`, `print` and the future control statements into `statement()`, leaving only declarations (`let`, `const`, `fun`, `class`) in `declaration()`. Decide whether `let` may appear as the body of a brace-less `if` (in the current grammar, it may not).

### C-06 · Exit code 0 and partial execution after errors (high)

**Status:** Fixed. Programs with errors do not run and the exit code is 65, 66 or 70.

- **Location:** `src/SourceRunner.cpp:16-37`, `src/Interpreter.cpp:48-61`, `src/Parser.cpp:338-343`.
- **Reproduction:** a file containing `let a = 1` (no `;`) prints the parse error and exits with code 0; a file with a parse error on line 2 and valid `print` statements afterwards runs the valid statements.
- **Cause:** `Parser::declaration` prints the error, synchronizes and returns `nullptr`; `runSource` always returns 0 and `Interpreter::interpret` catches each `RuntimeError` per statement and carries on.
- **Proposed fix:** have the parser accumulate errors and make `runSource` execute nothing if there were any (exit code 65, the `sysexits` convention); make a runtime error in file mode stop the program with code 70, while the REPL keeps its continue-on-error behavior. Make `SourceRunner` the only component responsible for reporting and for translating errors into exit codes.

### C-07 · Inconsistent exception hierarchy (high)

**Status:** Fixed. Every error derives from `KromaError`, and `RuntimeError`, `ValueError` and `IndexError` are caught at one point.

- **Location:** `include/errors/*.hpp`, `include/Utils.hpp:23-26`, `src/Interpreter.cpp:56`, `include/Value.hpp` (`asBool`, `asNumber`).
- **Reproduction:** `print "a" * 2;` prints `Operands must be numbers.` and exits with code 1 (`std::runtime_error`); `print !1;` exits with `[ValueError] Value is not a boolean` and code 1; `print f"{x";` exits with `[FStringError]` and code 1; `print 1 / 0;` only prints the error and continues (`RuntimeError`).
- **Cause:** `ValueError`, `FStringError`, `ParseError` and `RuntimeError` derive separately from `std::runtime_error`, and the interpreter only catches `RuntimeError`.
- **Proposed fix:** a `KromaError` base class with a kind (lexical, syntax, runtime), a message and a location; `ValueError` and the operand errors become `RuntimeError` carrying the token's location. A single catch point in `SourceRunner` and `ReplController`.

### C-08 · Errors without line or column (high)

**Status:** Fixed. Tokens carry line and column, and errors print the source line with a caret.

- **Location:** `src/Parser.cpp:255` and `src/Parser.cpp:421-426` (`primary`, `consume`), `src/Interpreter.cpp` (every `throw`), `include/Token.hpp` (only stores `line_`).
- **Reproduction:** `let a = 1` produces `[Parse Error] Expect ';' after variable declaration.` with no location; only "Invalid assignment target." includes `[line N]`.
- **Cause:** `consume` and `primary` throw `ParseError(message)` without a token; the interpreter does not have the operator token at hand; `Token` stores neither a column nor an offset.
- **Proposed fix:** add a column (and length) to `Token`; make `consume` and `primary` use `error(peek(), …)`; pass the operator token to the interpreter's `throw` sites; print `file:line:column: message` and, if feasible, the source line with a marker. Covers priority 13 of `TODO.md`.

### C-09 · Inconsistent truthiness (high)

**Status:** Fixed. `isTruthy()` is used everywhere.

- **Location:** `src/Interpreter.cpp:176-196` and `src/Interpreter.cpp:302-303` (use `asBool`), `src/Interpreter.cpp:388-397` (`isTrue`).
- **Reproduction:** `print true and 1;` and `print !1;` raise `Value is not a boolean`, while `if (0)` enters the `then` branch. Also, `and` and `or` return the operand (Python style), but only if the left one is a boolean.
- **Cause:** `if` uses `isTrue` (everything is truthy except `null` and `false`), while the logical operators and `!` require a strict boolean.
- **Proposed fix:** a single truthiness function on `Value` (`isTruthy`) used by `if`, `while`, `!`, `and` and `or`. Document the rule (proposal: `false` and `null` are falsy; optionally also `0`, `""` and `[]`).

### C-16 · Number formatting with `std::to_string` (medium)

**Status:** Fixed. Numbers print with `%.15g`.

- **Location:** `src/Value.cpp:59-70`.
- **Reproduction:** `print 0.0000001;` prints `0`; `print 1.0 / 3;` prints `0.333333`; a very large number is printed with all its digits.
- **Cause:** `std::to_string(double)` uses six fixed decimals and the trailing-zero trimming is manual.
- **Proposed fix:** `std::to_chars` (the shortest representation that round-trips to the same `double`) or `%.15g`; show integers without a decimal part. It should be decided together with the numeric model (integer and float) in phase 0.

### C-17 · List copies on every access (medium)

**Status:** Fixed. Lists are shared by reference and `asList()` returns a reference.

- **Location:** `include/Value.hpp:36` (`const std::vector<Value> asList() const` returns by value), `src/Environment.cpp:60-67` (`get` returns a copy), `src/Interpreter.cpp:128-162`.
- **Reproduction:** `a[i]` copies the whole list; a loop over a list of `n` elements costs O(n²). `let m = l;` copies the list (value semantics, which may not be the desired ones).
- **Cause:** `asList` returns a copy and `Value` stores the vector directly.
- **Proposed fix:** return `const std::vector<Value>&`; then choose between value and reference semantics (for example `std::shared_ptr<std::vector<Value>>`). It is a prerequisite for `a[i] = v`, dictionaries and objects.

### C-18 · Out-of-range negative indices wrap around (medium)

**Status:** Fixed. Negative indices are range-checked with an `IndexError`.

- **Location:** `src/Interpreter.cpp:149-153`.
- **Reproduction:** `print [1,2,3][-4];` prints `3` and `print [1,2,3][-7];` prints `3`.
- **Cause:** a negative index is reduced with a modulo instead of adding `n` and checking the range.
- **Proposed fix:** `idx += n` if negative, and raise an error if it is still outside `[0, n)`. Include the index and the length in the message and create the specific exception requested by the `#warning` at `Interpreter.cpp:157`. Add boundary tests to `tests/src/indexexpr.cpp`.

### C-19 · Large ranges with no sensible memory limit (medium)

**Status:** Fixed with a limit of 5,000,000 elements. Lazy ranges remain for the `for` loop (phase 2).

- **Location:** `src/Interpreter.cpp:243-258`.
- **Reproduction:** `print 1..40000000;` reserves tens of millions of `Value` objects (about 40 bytes each, over 1 GB in this case) and, with a 3 GB memory limit, ends in `std::bad_alloc`.
- **Cause:** the limit is 5·10⁷ elements and the range is always materialized as a list; moreover, the `x += step` accumulation drags floating-point error in fractional ranges.
- **Proposed fix:** lower the limit or, better, represent the range lazily (start, end, step) and materialize it only when indexing or printing; the roadmap's `for` loop traverses it without creating the list. Compute each element as `start + i * step`.

### C-20 · A variable cannot be redeclared in the REPL (medium)

**Status:** Fixed. The REPL allows redeclaring top-level variables.

- **Location:** `src/Environment.cpp:47-55`.
- **Reproduction:** in the REPL, `let a = 1;` followed by `let a = 2;` produces `Variable 'a' ya ha sido declarada en este scope.`.
- **Cause:** `define` rejects duplicates in the same scope, including the REPL's global one.
- **Proposed fix:** keep the error in files and allow redeclaration in the REPL's global scope (a flag in `Environment` or in `ReplController`).

## Scanner and f-strings

### C-10 · No comments, `%` or exponent notation (medium)

**Status:** Fixed. `#` comments, `%` and exponent notation. A power operator is not implemented.

- **Location:** `src/Scanner.cpp:128-179`, `src/TokenType.cpp`.
- **Reproduction:** `# note` and `print 10 % 3;` produce `Unknown token`; `print 1e3;` fails with `Se esperaba ';'`.
- **Proposed fix:** line comments with `#` or `//` (depending on the syntax decision) and block comments; `%`, `+=`, `-=` tokens, etc. if accepted; exponents in `scanNumber`; `_` digit separators if desired.

### C-11 · UTF-8 identifiers and signed `char` (medium)

**Status:** Fixed. Identifiers accept UTF-8.

- **Location:** `src/Scanner.cpp:27, 132, 145, 157`.
- **Reproduction:** `let año = 1;` produces `Unknown token` for each byte of the character.
- **Cause:** `std::isalnum`, `std::isdigit` and `std::isspace` receive a signed `char`; negative values are undefined behavior. Identifiers are limited to ASCII.
- **Proposed fix:** cast to `unsigned char` before calling `<cctype>` and decide whether identifiers admit UTF-8 bytes (`>= 0x80`) or Unicode letters. Strings already preserve UTF-8 correctly.

### C-12 · Lexical errors printed and discarded (medium)

**Status:** Fixed. Lexical errors are collected, with location, and stop the run.

- **Location:** `src/Scanner.cpp:83, 109, 115, 125, 178`.
- **Reproduction:** `print "abc;` prints `Unterminated string` from the scanner and then a secondary parse error.
- **Cause:** the scanner writes to `std::cerr`, returns the partial token stream and does not inform the caller.
- **Proposed fix:** create an error token or throw a lexical error with a location, collect them and present them through the same channel as the other errors (see C-07 and C-08).

### C-13 · F-strings: leftover tokens, fixed line and no brace escape (medium)

**Status:** Fixed. Leftover tokens, empty expressions and a lone `}` are errors; `{{` and `}}` escape braces; lines and columns are propagated.

- **Location:** `src/Parser.cpp:164-190`, `src/FStringScanner.cpp`.
- **Reproduction:** `print f"{1 2}";` prints `1` without an error; the lines of the inner tokens are always 1; there is no way to write a literal `{`.
- **Cause:** the sub-parser calls `expression()` and does not check that it consumed all the tokens; `FStringScanner` and `Scanner` start at line 1; there is no `{{`.
- **Proposed fix:** require end of input after the expression, propagate the f-string's starting line, accept `{{` and `}}`, and turn `FStringError` into a syntax error with a location. Also review quotes inside the expression (`f"{d["a"]}"` is not possible today because the string ends at the first quote).

### C-15 · Reference to `std::vector<Token>` and empty-bodied `if` (low)

**Status:** Fixed. The parser owns its tokens and the empty `if` statements are gone.

- **Location:** `include/Parser.hpp:25`, `src/Parser.cpp:331-334, 383-388`.
- **Cause:** `Parser` stores `const std::vector<Token>&`; if the vector is destroyed before the parser, the reference dangles. The empty `if (match(...)) ;` statements generate five `-Wempty-body` warnings.
- **Proposed fix:** store the vector by value or as a `std::span`, and remove the empty `if` statements together with C-04.

## Parser and AST

### C-14 · Assignment only to variables; `SetIndexExpr` does not compile (high)

**Status:** Fixed. `SetIndexExpr` is rewritten and `a[i] = v` works, nested too.

- **Location:** `src/Parser.cpp:48-66`, `include/expressions/SetIndexExpr.hpp:33-38`.
- **Reproduction:** `let b = [1,2]; b[0] = 3;` produces `Invalid assignment target.`.
- **Cause:** `assignment()` only accepts `VariableExpr` as a target. `SetIndexExpr` uses a multi-character literal (`'visitor.visit(*this)'`), has the `target()` and `index()` accessors swapped and is not in any visitor.
- **Proposed fix:** rewrite `SetIndexExpr`, add it to `ExprVisitor`, `InterpreterVisitor` and `ATSPrinter`, and generate it in `assignment()` when the target is an `IndexExpr`. Depends on C-17. The same structure later serves for `SetExpr` (properties).

### C-21 · Headers that do not compile and empty files (high)

**Status:** Fixed. The headers compile and are checked for self-containment; their evaluation raises "not supported yet". The empty stubs were removed.

- **Location:** `include/stmt/FunctionStmt.hpp`, `ClassStmt.hpp`, `ForEachStmt.hpp`, `ForRangeStmt.hpp`, `include/expressions/SetIndexExpr.hpp`; empty: `WhileStmt.hpp`, `BreakStmt.hpp`, `ContinueStmt.hpp`, `ImportStmt.hpp`, `ThrowStmt.hpp`.
- **Cause:** errors such as `isOperator = false` without a type, `unique_ptr` without `std::`, `override` on an out-of-class definition, `visitor.visitForEachStmt()` without an argument, private constructors (a `class` without `public:`), a `modifiers()` definition whose return type differs from its declaration, and missing `;` or `<ranges>`. They go unnoticed today because nobody includes them.
- **Proposed fix:** complete each node when its feature is implemented (see the roadmap); meanwhile, add a test that includes every header to detect breakage, or move them out of `include/` until they are ready.

### C-22 · Incomplete `ATSPrinter` and `-d` without a tree (medium)

**Status:** Fixed. `ASTPrinter` covers every node and `-d` prints the tokens by name and the tree.

- **Location:** `src/ATSPrinter.cpp:150-199`, `include/ATSPrinter.hpp`, `src/SourceRunner.cpp:31-34`.
- **Reproduction:** `kroma -d file.kro` prints the tokens (as type numbers) but not the tree; in the REPL, an `if` or a block prints `[unimplemented]`.
- **Proposed fix:** implement the remaining `visit*Stmt` methods, print token types by name (today `Token::toString` shows the `enum`'s integer), and call the printer from `SourceRunner`. Rename `ATSPrinter` to `ASTPrinter` (the current name is a typo of "AST").

### C-23 · Four places to touch for each new node (medium)

**Status:** Partially fixed. The visitors are consistently `const` and `SetIndexExpr` is wired in, but a new node still touches `ExprVisitor`, `InterpreterVisitor`, `ASTPrinter` and the test visitors. Pending for phase 3.

- **Location:** `ExprVisitor`, `StmtVisitor`, `InterpreterVisitor`, `ATSPrinter`, `Interpreter`, plus `tests/include/Test*Visitor.hpp`.
- **Cause:** each node has two `accept` methods (text and evaluation) and the visitors are declared separately; `StmtVisitor` mixes `const` and non-`const` methods and the `Stmt` ones return no value.
- **Proposed fix:** unify into a single visitor template (`Visitor<R>`) or, for a tree-walking interpreter of this size, a single visitor with a generic return type; make `const` consistent. It is best done before adding the ~10 pending nodes.

## Errors, headers and dead code

### C-24 · Messages in two languages and inconsistent prefixes (low)

**Status:** Fixed. English messages with a common prefix.

- **Location:** `include/errors/*.hpp`, `src/Interpreter.cpp`, `src/Parser.cpp`.
- **Cause:** Spanish and English are mixed within the same program; `ValueError` produces `[ValueError]` in `what()` and `[Value Error]` in `message()`.
- **Proposed fix:** choose a language (a phase 0 decision; the project documentation is now in English, so English messages are the natural choice) and centralize the texts in a single error base class (C-07).

### C-25 · `ParseError.hpp` and `RuntimeError.hpp` are not self-contained (low)

**Status:** Fixed. A CMake object library compiles every header on its own.

- **Location:** `include/errors/ParseError.hpp`, `include/errors/RuntimeError.hpp`.
- **Cause:** they use `std::runtime_error`, `std::string` and `std::cerr` without including `<stdexcept>`, `<string>` or `<iostream>`; they compile only because of include order.
- **Proposed fix:** add the includes and a test that compiles each header in isolation.

### C-26 · Duplicates and unused members (low)

**Status:** Fixed. `IO.cpp`, `Utils.hpp` and the unused members were removed.

- **Location:** `src/Token.cpp` and `src/IO.cpp` (both define `operator<<(ostream&, const Token&)`; only `IO.cpp` is in CMake), `FStringScanner::tokens`, `ReplController::error`, `report` and `hadError_`, `Scanner` with a `std::list<Token>` that is copied to a `vector`, `Interpreter::printVariables`.
- **Proposed fix:** keep one definition of the operator, remove the unused members and use `std::vector` in the scanner.

## CLI and REPL

### C-27 · The REPL does not accept multi-line input (high)

**Status:** Fixed. Input with open brackets continues with the `... ` prompt.

- **Location:** `src/REPL.cpp:40-78`, `src/ReplController.cpp:14-58`.
- **Reproduction:** typing `{` and pressing Enter produces `Se esperaba '}' para cerrar el bloque.`; a block, function or class cannot be defined across several lines.
- **Cause:** each line is scanned, parsed and executed separately.
- **Proposed fix:** accumulate lines while the parser reports "incomplete input" (unclosed braces or parentheses, open string) and show a continuation prompt (`... `). Essential before functions and classes.

### C-28 · Unsafe `SIGINT` handler (medium)

**Status:** Fixed. The handler only sets a flag and calls `write`; readline ends the read from an event hook.

- **Location:** `src/REPL.cpp:13-22`.
- **Cause:** the handler uses `std::cout` and readline functions, which are not safe in a signal handler; `interrupted` is a global variable with external linkage; `exit` and `quit` are hard-coded in the REPL and are not part of the language.
- **Proposed fix:** use readline's signal handling (`rl_catch_signals`) or a `volatile sig_atomic_t` flag and act outside the handler; let `Ctrl+C` cancel the current line and `Ctrl+D` exit.

### C-29 · `ArgumentParser` terminates the process and lacks options (medium)

**Status:** Fixed. `parse` does not call `exit`, `helpRequested()` reports `-h`, unknown options and missing values are errors, and `--` ends the options. `-e` and `--version` were added.

- **Location:** `src/ArgumentParser.cpp:99-114`, `src/main.cpp`.
- **Reproduction:** `kroma --version` is interpreted as a file name (`Cannot open file: --version`); `kroma a b` prints the help and fails; there is no `-e` to run a snippet, and no `--` separator.
- **Cause:** `parse` calls `std::exit(0)` if help was requested (it cannot be tested without ending the process); there is no version option; positional detection uses `names[0][0] != '-'`.
- **Proposed fix:** make `parse` return a result instead of exiting; add `--version`, `-e/--eval` and the `run` subcommand if the specification is kept (see C-35).

## Build, infrastructure and tests

### C-30 · Catch2 is not obtained in a clean clone (high)

**Status:** Fixed. Catch2 comes from `third_party/Catch2`, an installed copy or a download (`KROMA_FETCH_CATCH2` forces it).

- **Location:** `.gitignore` (excludes `third_party/`), `config/tests.cmake`.
- **Cause:** `third_party/Catch2` exists only on the author's machine and is not declared as a submodule; `-DBUILD_TESTS=ON` fails on any other machine.
- **Proposed fix:** use `FetchContent` with a pinned Catch2 v3 version (or a git submodule) and stop ignoring `third_party/` if the submodule route is chosen.

### C-31 · CMake: minimum version, macOS compiler, readline and test list (medium)

**Status:** Fixed. CMake 3.20, targets, readline lookup, test sources by glob and the macOS prefix.

- **Location:** `CMakeLists.txt:1`, `config/build.cmake`, `config/mac.cmake`, `config/tests.cmake`.
- **Cause:** `cmake_minimum_required(3.10)` is insufficient for `CMAKE_CXX_STANDARD 23` (3.20 is needed); `config/mac.cmake` sets the compiler after `project()`, so it has no effect; `readline` is linked with no `find_package` or check (on macOS it requires Homebrew paths); `include_directories` is global; `CMAKE_CXX_FLAGS_DEBUG` is overwritten and discards user options; tests are listed by hand in `config/tests.cmake`, and a new file is not built if it is forgotten.
- **Proposed fix:** raise the minimum version, use `target_include_directories` and `target_compile_features(cxx_std_23)`, look for readline with `find_library`/`find_package` and fail with a clear message, remove or move the macOS configuration before `project()`, and use `file(GLOB_RECURSE … CONFIGURE_DEPENDS)` for the tests.

### C-32 · `Version.hpp.in` does not substitute major, minor or patch (low)

**Status:** Fixed. `Version.hpp` substitutes every component.

- **Location:** `include/Version.hpp.in:6-8`.
- **Reproduction:** `build/debug/include/Version.hpp` literally contains `@PROJECT_VERSION_MAJOR @`.
- **Proposed fix:** remove the space before the closing at-sign.

### C-33 · No CI, automatic formatting, sanitizers or end-to-end tests (medium)

**Status:** Fixed. Sanitizer option, `-Werror` option, end-to-end runner, header checks, `.clang-format` and a manually triggered CI workflow. `clang-tidy` is not set up.

- **Proposed fix:** a GitHub Actions workflow that builds in `debug` and `release`, runs `ctest` and a variant with `-fsanitize=address,undefined`; a `.clang-format` consistent with the current style; and a `tests/e2e/` directory with pairs of `program.kro` and `program.out` (expected output and exit code) run by CTest.

### C-34 · No coverage of scanner, parser, interpreter or errors (high)

**Status:** Fixed. 123 test cases across scanner, parser, interpreter, errors, REPL, values, argument parser and `.kro` scripts.

- **State:** 49 cases and 221 assertions, all passing; none exercises the parser or the complete pipeline.
- **Proposed fix:** scanner tests (all tokens, strings, escapes, numbers, errors), parser tests (precedence, associativity, recovery, errors with a location), interpreter tests (every operator and every error kind) and an end-to-end set (C-33). Each fix in this catalog must arrive with its regression test.

## Documentation

### C-35 · Specification, grammar and implementation contradict each other (high)

**Status:** Fixed. `docs/specification.md` and `docs/grammar.md` describe the implementation.

- **Location:** `documentation/specification.md`, `documentation/grammar.md`.
- **Cause:** see the comparison table in [current-state.md](current-state.md). Without a reference syntax, it is impossible to decide what is a defect and what is a feature.
- **Proposed fix:** decide the syntax (phase 0 of the [roadmap](roadmap.md)) and rewrite both documents so they describe what the interpreter does, marking what is planned in a separate section.

### C-36 · Outdated grammar and `TODO.md` (medium)

**Status:** Fixed. The grammar was rewritten and `TODO.md` updated.

- **Cause:** the grammar omits indexing, `by`, f-strings and multi-element lists, and `TODO.md` mixes tasks of very different granularity (priority 7 spans functions, closures and calls) without exit criteria.
- **Proposed fix:** derive `TODO.md` from the roadmap, with verifiable criteria, and consolidate `documentation/` into `docs/`.
