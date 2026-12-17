# Estado actual de Kroma

Diagnóstico del repositorio en el commit `e7fa861` (rama `devel`). Las afirmaciones sobre comportamiento se verificaron ejecutando `build/debug/bin/kroma` con scripts de una o dos líneas; los identificadores `C-xx` remiten a [correcciones.md](correcciones.md).

## Arquitectura

```
main.cpp
 ├─ ArgumentParser            opciones de línea de comandos (filename, -d, -h)
 ├─ sin archivo → REPL + ReplController
 └─ con archivo → SourceRunner::runFile

Scanner / FStringScanner  →  Parser  →  AST (Expr + Stmt)  →  Interpreter
                                                               ├─ Environment (alcances)
                                                               └─ Value (variant)
```

Tanto `Expr` como `Stmt` implementan dos visitantes: uno de texto (`ExprVisitor`, `StmtVisitor`, usado por `ATSPrinter`) y uno de evaluación (`InterpreterVisitor`). Los nodos del AST son clases solo de cabecera en `include/expressions` e `include/stmt`.

## Inventario de módulos

| Módulo | Archivos | Estado |
| --- | --- | --- |
| Tokens | `Token`, `TokenType` | Funcional; `Token.cpp` no está en CMake y duplica a `IO.cpp` |
| Scanner | `BaseScanner`, `Scanner`, `FStringScanner` | Funcional con carencias (sin comentarios, `%`, exponentes ni UTF-8 en identificadores) |
| Parser | `Parser` | Parcial: expresiones completas; sentencias solo `let`, `const`, `print`, `if`, bloque y expresión |
| AST de expresiones | 14 clases | 10 evaluables; `Grouping`, `Call`, `Get` devuelven texto de relleno y `SetIndex` no compila |
| AST de sentencias | 15 clases | 5 funcionales (`Block`, `Expression`, `If`, `Print`, `Var`); `Return` compila pero su evaluación está vacía y el parser no la construye; `Function`, `Class`, `ForEach`, `ForRange` no compilan; `While`, `Break`, `Continue`, `Import`, `Throw` son archivos vacíos |
| Intérprete | `Interpreter`, `Environment`, `Value`, `Utils` | Funcional para el subconjunto soportado |
| AST impreso | `ATSPrinter` | Expresiones completas; casi todas las sentencias devuelven "[unimplemented]" |
| CLI | `ArgumentParser`, `main`, `SourceRunner` | Funcional; sin códigos de salida correctos |
| REPL | `REPL`, `ReplController`, `CommandListener` | Funcional de una línea por vez |

## Características del lenguaje

| Característica | Estado | Ejemplo o nota |
| --- | --- | --- |
| Variables `let` y `const` | Funciona | Redeclarar en el mismo alcance falla, también en el REPL |
| Alcance de bloque | Funciona | `{ let a = 2; }` no altera el `a` exterior |
| Números, cadenas, `null` | Funciona | Todo número es `double` |
| `true` y `false` | Roto | Se evalúan como `1` y `0` (C-01) |
| Aritmética `+ - * /` | Funciona | `+` también concatena cadenas; división por cero se detecta |
| Módulo `%`, potencia, exponentes `1e3` | Ausente | `%` es "Unknown token" |
| Comparaciones `== != < <= > >=` | Roto | Se parsean, el intérprete las rechaza (C-02) |
| `and` y `or` | Parcial | Solo aceptan booleanos reales; con `true` ya falla por C-01 (C-09) |
| `!` y `-` unarios | Parcial | `!1` lanza error en vez de usar veracidad (C-09) |
| Agrupación `( )` | Roto | Devuelve texto de relleno (C-03) |
| F-strings | Funciona | `f"v={1+2}"` produce `v=3`; sin escape de `{`; línea siempre 1 |
| Listas `[1, 2]` | Funciona | Se imprimen como `[1, 2]`; anidadas funcionan |
| Rangos `a..b by s` | Funciona | Inclusivo en el extremo, ascendente y descendente, con validaciones |
| Indexación `a[i]` | Funciona | Índices negativos con módulo; solo listas (no cadenas) |
| Asignación por índice `a[i] = v` | Ausente | "Invalid assignment target" (C-14) |
| `if` / `else` | Parcial | Con llaves funciona; `else if` y `if (c) print x;` fallan (C-05) |
| `while`, `for`, `break`, `continue` | Ausente | El parser consume `for` y continúa mal; `while` ni siquiera se reconoce |
| Funciones, `return`, closures | Ausente | `fun` se consume y la construcción se descarta (C-04) |
| Llamadas `f(x)` | Roto | Se parsean, la evaluación devuelve texto de relleno (C-03) |
| Propiedades `a.b` | Roto | Igual que las llamadas |
| Clases, `this`, `super` | Ausente | Tokens definidos, sin parser ni intérprete |
| Diccionarios (`map`) | Ausente | Sin literal ni tipo en `Value` |
| Módulos / `import` | Ausente | Archivo vacío |
| Errores como valor, `try`, `fail` | Ausente | Solo existe `throw` interno de C++ |
| Funciones integradas (`len`, `type`…) | Ausente | No existe mecanismo de funciones nativas |
| Comentarios | Ausente | `#` es "Unknown token" |
| Canvas y `loop` | Ausente | Solo en la especificación |

## Pruebas

La suite usa Catch2 v3 y se compila con `-DBUILD_TESTS=ON`: 49 casos y 221 aserciones, todos pasan. Cubren `ArgumentParser`, `Environment`, `FStringScanner`, `Token`, `TokenType`, `Value`, los nodos `IndexExpr`, `ListExpr` y `RangeExpr` con evaluación, y los nodos `ExpressionStmt`, `ReturnStmt` y `VarStmt` de forma aislada. No hay pruebas de `Scanner`, `Parser`, `Interpreter` como tubería, `SourceRunner`, mensajes de error ni de scripts `.kro` completos. Los defectos C-01 a C-05 habrían aparecido con cualquier prueba de extremo a extremo.

## Compilación

- CMake con `cmake_minimum_required(3.10)` y C++23 fijado en `config/build.cmake`; el tipo por defecto es `Debug` con `-Wall -Wextra -pedantic`.
- Dependencias: GNU readline (enlazada sin comprobar su existencia) y Catch2 v3 en `third_party/Catch2`. Ese directorio está ignorado por git y no es un submódulo, de modo que un clon limpio no puede compilar las pruebas.
- Una compilación debug limpia produce 24 advertencias: 7 de `#warning` explícitos (`GroupingExpr`, `CallExpr` y `GetExpr`, repetidos en cada unidad que los incluye, e `Interpreter.cpp`; `SetIndexExpr.hpp` tiene otro, pero no se incluye en ninguna parte), 12 por parámetros sin usar (`ATSPrinter` y `*Expr::accept`) y 5 por `if` con cuerpo vacío en `Parser.cpp`.
- `include/Version.hpp.in` escribe `@PROJECT_VERSION_MAJOR @` con un espacio, por lo que `PROJECT_VERSION_MAJOR/MINOR/PATCH` no se sustituyen; solo `PROJECT_VERSION` es correcto.
- No hay integración continua, `.clang-format`, ejecución con sanitizers ni objetivo de instalación.

## Especificación, gramática e implementación

| Aspecto | `specification.md` | `grammar.md` | Implementación |
| --- | --- | --- | --- |
| Bloques | Llaves en el ejemplo, "indentation-based" en el resumen | Llaves | Llaves |
| Fin de sentencia | Sin `;` | `;` obligatorio | `;` obligatorio |
| Función | `def` | `fun` | `fun` (sin parser) |
| `print` | Función `print(...)` | Sentencia | Sentencia |
| `if` | `if cond {` | `if (cond)` | `if (cond)` |
| Constantes y variables | `let`, `const` | `let`, `const` | `let`, `const` |
| Rangos `..` y `by` | Solo `0..10` en un `for`, sin `by` | Sí, con `by` | Implementado |
| Listas, indexación | `list` como tipo | Sin indexación en `call` | Implementado |
| F-strings | No aparece | No aparece | Implementado |
| CLI | `kroma run`, `build`, `webbuild` | No aplica | `kroma archivo.kro`, `-d` |
| `loop`, `fail`, `try`, canvas | Descritos | No aparecen | Ausentes |
| Palabras reservadas | `def`, `loop`, `import`, `from`, `as`, `not`… | `fun`, `class`, `print`… | Tokens para `fun`, `class`, `print`, `by`; faltan `loop`, `import`, `from`, `as`, `not`, `break`, `continue`, `in` |

La gramática tampoco refleja lo ya implementado: omite el índice `a[i]`, los rangos con `by`, las f-strings y la lista literal como forma de `primary` (aparece como `"[" expression "]"`). `TODO.md` ordena 13 prioridades, de las cuales solo la primera (modo archivo) está completa.
