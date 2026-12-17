# Kroma grammar

The grammar the parser implements, in EBNF. Constructs marked **(not supported yet)** are recognized only to report a clear error: the parser skips the whole construct and the program does not run.

## Lexical elements

```ebnf
NUMBER      → DIGIT+ ( "." DIGIT+ )? ( ( "e" | "E" ) ( "+" | "-" )? DIGIT+ )? ;
STRING      → '"' character* '"' | "'" character* "'" ;
FSTRING     → "f" STRING ;
IDENTIFIER  → ( LETTER | "_" ) ( LETTER | DIGIT | "_" )* ;
COMMENT     → "#" any character up to the end of the line ;
```

- `LETTER` is an ASCII letter or any byte of a UTF-8 sequence, so `año` is a valid identifier.
- Strings cannot span several lines. Escapes: `\n`, `\t`, `\r`, `\0`, `\"`, `\'` and `\\`. Any other escape is a lexical error.
- `1..5` is a range, not the number `1.` followed by `.5`: a `.` after the digits only belongs to the number when a digit follows it.
- Inside an f-string, `{expression}` interpolates the value of an expression, `{{` is a literal `{` and `}}` is a literal `}`. An empty `{}` or a lone `}` is an error.
- Whitespace and comments separate tokens and are otherwise ignored.

Reserved words: `and`, `break`, `by`, `class`, `const`, `continue`, `else`, `false`, `for`, `fun`, `if`, `let`, `null`, `or`, `print`, `return`, `super`, `this`, `true`, `while`.

## Syntax

```ebnf
program        → declaration* EOF ;

declaration    → varDecl
               | funDecl                   (not supported yet)
               | classDecl                 (not supported yet)
               | statement ;

varDecl        → ( "let" | "const" ) IDENTIFIER ( "=" expression )? ";" ;
funDecl        → "fun" IDENTIFIER "(" parameters? ")" block ;
classDecl      → "class" IDENTIFIER ( "<" IDENTIFIER )? "{" function* "}" ;

statement      → exprStmt
               | printStmt
               | ifStmt
               | block
               | whileStmt                 (not supported yet)
               | forStmt                   (not supported yet)
               | returnStmt                (not supported yet)
               | "break" ";"               (not supported yet)
               | "continue" ";"            (not supported yet) ;

exprStmt       → expression ";" ;
printStmt      → "print" expression ";" ;
ifStmt         → "if" "(" expression ")" statement ( "else" statement )? ;
block          → "{" declaration* "}" ;
```

The body of an `if` or `else` is a `statement`, so `let` and `const` are only allowed inside a block. `else if` is an `else` whose statement is another `ifStmt`.

```ebnf
expression     → assignment ;

assignment     → ( IDENTIFIER | indexExpr ) "=" assignment
               | logicOr ;

logicOr        → logicAnd ( "or" logicAnd )* ;
logicAnd       → equality ( "and" equality )* ;
equality       → comparison ( ( "==" | "!=" ) comparison )* ;
comparison     → range ( ( "<" | "<=" | ">" | ">=" ) range )* ;
range          → term ( ".." term ( "by" term )? )? ;
term           → factor ( ( "+" | "-" ) factor )* ;
factor         → unary ( ( "*" | "/" | "%" ) unary )* ;
unary          → ( "!" | "-" ) unary | call ;
call           → primary ( "(" arguments? ")"          (not supported yet)
                         | "." IDENTIFIER              (not supported yet)
                         | "[" expression "]" )* ;
arguments      → expression ( "," expression )* ;

primary        → NUMBER | STRING | FSTRING
               | "true" | "false" | "null"
               | IDENTIFIER
               | "(" expression ")"
               | "[" ( expression ( "," expression )* )? "]" ;
```

- A range is not chained: `1..5..9` is an error.
- The target of an assignment is a variable or an index (`a[0] = 1`, `a[0][1] = 2`). Anything else is an "Invalid assignment target" error.
- `and` and `or` short-circuit and return one of their operands.

## Semantics in one place

| Aspect | Rule |
| --- | --- |
| Truthiness | Only `false` and `null` are falsy; `0`, `""` and `[]` are truthy |
| Equality | Values of different types are never equal; lists compare by content |
| Ordering | `<`, `<=`, `>`, `>=` work on two numbers or two strings |
| `+` | Adds two numbers or concatenates two strings |
| `%` | Result with the sign of the divisor (`-7 % 3` is `2`); modulo by zero is an error |
| Range | `a..b` includes both ends; the default step is `1` or `-1` depending on the direction; a step of `0` or one that points away from the end is an error; at most 5,000,000 elements |
| Lists | Reference semantics: `let b = a; b[0] = 1;` also changes `a` |
| Indexing | Integer index; negative indices count from the end; an index out of range is an error |
| Scope | A block opens a scope; redeclaring in the same scope is an error (except in the REPL) |
| Numbers | Always `double`; printed with up to 15 significant digits (`0.1 + 0.2` prints `0.3`, `3.0` prints `3`) |
