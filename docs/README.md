# Kroma documentation

Analysis, decisions and plan for Kroma, plus the language reference. The analysis was done on commit `e7fa861` of the `devel` branch; the documents describe the code as it is now.

## Documents

| Document | Contents |
| --- | --- |
| [current-state.md](current-state.md) | Architecture, module inventory, language feature table, tests and build |
| [fixes.md](fixes.md) | Defect catalog (C-01 to C-36) with the status of each one |
| [roadmap.md](roadmap.md) | Phased plan to add what is missing, with its progress |
| [decisions.md](decisions.md) | Design decisions taken |
| [specification.md](specification.md) | The language as implemented, and what is planned |
| [grammar.md](grammar.md) | The grammar the parser implements |

## Summary

Kroma is a tree-walking interpreter written in C++23 with a scanner, parser, AST and interpreter pipeline, plus a readline-based REPL and a file mode. It runs variables, arithmetic, comparisons, strings, f-strings, lists with index assignment, ranges, `if` / `else if` / `else`, blocks and comments, and reports lexical, syntax and runtime errors with their location.

All the defects in the catalog are fixed except two that are partial: calls and property access report "not supported yet" until functions and maps exist (C-03), and adding an AST node still touches four places (C-23). Functions, loops, maps, classes and modules are the next steps of the [roadmap](roadmap.md); until then the parser reports them with an explicit error.
