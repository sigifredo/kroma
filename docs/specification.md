# Kroma language specification

Kroma is a dynamic language for creative and interactive media. This document describes the language as the interpreter implements it today and, separately, what is planned. The exact syntax is in [grammar.md](grammar.md); the design decisions are in [decisions.md](decisions.md).

## Overview

- **Typing:** dynamic, with no type annotations.
- **Execution:** tree-walking interpreter, in a file or in a REPL.
- **File extension:** `.kro`.
- **Syntax:** braces for blocks, `;` ending each statement, `#` line comments.
- **Command line:** `kroma file.kro` runs a file, `kroma -e "code"` runs a string and `kroma` with no arguments starts the REPL.

## Types

| Type | Literal | Notes |
| --- | --- | --- |
| `null` | `null` | The absence of a value; an uninitialized variable is `null` |
| `bool` | `true`, `false` | |
| `number` | `42`, `3.14`, `1e3` | A 64-bit floating point number |
| `string` | `"text"`, `'text'` | Immutable; `+` concatenates |
| `list` | `[1, "a", [2]]` | Mutable, with reference semantics |

`f"Hello, {name}"` builds a string by evaluating each `{expression}`.

## Variables

```kroma
let name = "Kroma";   # can be reassigned
const limit = 3;      # cannot be reassigned
let nothing;          # null
```

A block (`{ ... }`) opens a scope. Declaring the same name twice in a scope is an error, except at the top level of the REPL, where it replaces the previous declaration. Assigning to a constant or to an undeclared variable is an error.

## Operators

From the lowest to the highest precedence: assignment (`=`), `or`, `and`, `==` `!=`, `<` `<=` `>` `>=`, range (`..` `by`), `+` `-`, `*` `/` `%`, unary `!` `-`, indexing `[ ]`.

## Control flow

```kroma
if (temperature > 30) {
    print "hot";
} else if (temperature > 15) {
    print "mild";
} else {
    print "cold";
}
```

The condition is always in parentheses. `let` and `const` are only allowed inside a block.

## Lists and ranges

```kroma
let squares = 1..5;      # [1, 2, 3, 4, 5]
let odd = 1..9 by 2;     # [1, 3, 5, 7, 9]
let down = 5..1 by -2;   # [5, 3, 1]

squares[0] = 10;
print squares[-1];       # 5
```

## Errors and exit codes

Every error carries the line and column where it happened, and the interpreter prints it with the offending source line:

```
program.kro:3:11: Runtime Error: Index 5 is out of range for a list of length 3.
 3 | print list[5];
   |           ^
```

There are three kinds: `Lexical Error`, `Syntax Error` and `Runtime Error`. A program with lexical or syntax errors does not run at all; all of its errors are reported. A runtime error stops the program.

| Code | Meaning |
| --- | --- |
| 0 | Success |
| 64 | Invalid command line |
| 65 | The source has lexical or syntax errors |
| 66 | The file cannot be opened |
| 70 | Runtime error |

## Planned

These features are recognized by the parser but report "not supported yet". Their order is in [roadmap.md](roadmap.md).

- `while`, `for ... in`, `break`, `continue`.
- Functions (`fun`), `return`, closures, calls and built-in functions.
- Maps (dictionaries) and property access (`a.b`).
- Modules (`import`), including native modules and, optionally, Python modules (`import py.numpy`).
- Error values (`fail`, `try`, `is_error`, `panic`).
- Classes (`class`, `this`, `super`).
- The canvas API and `loop` for creative media, and the native modules `sound`, `midi`, `device`, `web`, `ml` and `anim`.
