# Catálogo de correcciones

Defectos y deudas técnicas detectados en el commit `e7fa861`. Cada entrada indica severidad, ubicación, cómo reproducirlo con `build/debug/bin/kroma archivo.kro`, la causa y la corrección propuesta. Ninguna está implementada.

Severidades: **crítica** (resultado incorrecto en programas simples o bloqueo de otras funciones), **alta** (error visible o riesgo real), **media** (limitación o mantenimiento difícil), **baja** (limpieza).

## Resumen

| ID | Componente | Severidad | Título |
| --- | --- | --- | --- |
| C-01 | Valores / parser | Crítica | `true` y `false` se evalúan como `1` y `0` |
| C-02 | Intérprete | Crítica | Comparaciones no implementadas |
| C-03 | AST / intérprete | Crítica | Agrupación, llamada y propiedad devuelven texto de relleno |
| C-04 | Parser | Crítica | `fun`, `class`, `for` y `return` se consumen sin construir nada |
| C-05 | Parser | Alta | `else if` e `if` sin llaves con `print` o `let` fallan |
| C-06 | CLI / ejecución | Alta | Código de salida 0 y ejecución parcial tras errores |
| C-07 | Errores | Alta | Jerarquía de excepciones inconsistente |
| C-08 | Errores | Alta | Errores sin línea ni columna |
| C-09 | Intérprete | Alta | Veracidad inconsistente (`!`, `and`, `or` frente a `if`) |
| C-10 | Scanner | Media | Sin comentarios, `%` ni notación exponencial |
| C-11 | Scanner | Media | Identificadores con UTF-8 y `char` con signo |
| C-12 | Scanner | Media | Errores léxicos impresos y descartados |
| C-13 | F-strings | Media | Tokens sobrantes ignorados, línea fija, sin escape de llaves |
| C-14 | Parser / AST | Alta | Asignación solo a variables; `SetIndexExpr` no compila |
| C-15 | Parser | Baja | Referencia a `std::vector<Token>` y `if` con cuerpo vacío |
| C-16 | Valores | Media | Formato de números con `std::to_string` |
| C-17 | Valores | Media | Copias de listas en cada acceso |
| C-18 | Intérprete | Media | Índices negativos fuera de rango dan la vuelta |
| C-19 | Intérprete | Media | Rangos grandes sin límite de memoria razonable |
| C-20 | Entorno / REPL | Media | No se puede redeclarar una variable en el REPL |
| C-21 | AST | Alta | Cabeceras que no compilan y archivos vacíos |
| C-22 | AST impreso | Media | `ATSPrinter` incompleto y `-d` sin árbol |
| C-23 | Visitantes | Media | Cuatro lugares que tocar por cada nodo nuevo |
| C-24 | Errores | Baja | Mensajes en dos idiomas y prefijos inconsistentes |
| C-25 | Cabeceras | Baja | `ParseError.hpp` y `RuntimeError.hpp` no son autocontenidos |
| C-26 | Código muerto | Baja | Duplicados y miembros sin uso |
| C-27 | REPL | Alta | No acepta entrada de varias líneas |
| C-28 | REPL | Media | Manejador de `SIGINT` no seguro |
| C-29 | CLI | Media | `ArgumentParser` termina el proceso y le faltan opciones |
| C-30 | Build | Alta | Catch2 no se obtiene en un clon limpio |
| C-31 | Build | Media | CMake: versión mínima, compilador en macOS, readline y lista de pruebas |
| C-32 | Build | Baja | `Version.hpp.in` no sustituye mayor, menor ni parche |
| C-33 | Infraestructura | Media | Sin CI, formato automático, sanitizers ni pruebas de extremo a extremo |
| C-34 | Pruebas | Alta | Sin cobertura de scanner, parser, intérprete ni errores |
| C-35 | Documentación | Alta | Especificación, gramática e implementación se contradicen |
| C-36 | Documentación | Media | Gramática y `TODO.md` desactualizados |

## Valores, parser e intérprete

### C-01 · `true` y `false` se evalúan como `1` y `0` (crítica)

- **Ubicación:** `src/Parser.cpp:221-224`, `include/Value.hpp:21-26`.
- **Reproducción:** `print true;` imprime `1`; `if (false) { print "then"; } else { print "else"; }` imprime `then`; `let t = true; print t;` imprime `1`.
- **Causa:** `Value(const bool&)` es `explicit`, de modo que `std::make_unique<LiteralExpr>(false)` convierte implícitamente `bool` a `int` y usa `Value(const int&)`. El valor queda como número y `isTrue` lo trata como verdadero siempre.
- **Corrección propuesta:** construir `LiteralExpr(Value(true))` de forma explícita y, mejor, eliminar la ambigüedad de constructores (hacer explícitos los numéricos o agregar una fábrica `Value::boolean`). Agregar una prueba de extremo a extremo que imprima ambos literales y recorra las ramas de un `if`.

### C-02 · Comparaciones no implementadas (crítica)

- **Ubicación:** `src/Interpreter.cpp:76-114` (`visitBinaryExpr`, caso `default`).
- **Reproducción:** `print 1 == 1;`, `print 2 < 3;`, `print 1 > 0;` fallan con `[Runtime Error] Unknown binary operator.`.
- **Causa:** el parser genera `BinaryExpr` para `== != < <= > >=`, pero el `switch` solo trata `+ - * /`.
- **Corrección propuesta:** agregar los seis operadores. Igualdad estructural para cualquier par de tipos (`Value::operator==` ya existe; decidir si `1 == true` es falso); orden solo para número con número y cadena con cadena, con error claro en otros casos. Cubrir con pruebas de tabla.

### C-03 · Agrupación, llamada y propiedad devuelven texto de relleno (crítica)

- **Ubicación:** `include/expressions/GroupingExpr.hpp:99-100`, `CallExpr.hpp:157-158`, `GetExpr.hpp:118-119`; `include/InterpreterVisitor.hpp` no declara `visitGroupingExpr`, `visitCallExpr` ni `visitGetExpr`.
- **Reproducción:** `print (1+2);` imprime `visitor.visitGroupingExpr(*this)`. Cualquier expresión con paréntesis, como `(a + b) * c`, produce basura o un error de tipos.
- **Causa:** los `accept` de evaluación devuelven una cadena literal y llevan un `#warning` como recordatorio.
- **Corrección propuesta:** declarar los tres métodos en `InterpreterVisitor`, implementarlos en `Interpreter` (la agrupación evalúa su subexpresión; llamada y propiedad dependen de C-04 y de la fase de funciones) y eliminar los `#warning`. La agrupación debe arreglarse primero, porque es trivial y desbloquea la aritmética con paréntesis.

### C-04 · `fun`, `class`, `for` y `return` se consumen sin construir nada (crítica)

- **Ubicación:** `src/Parser.cpp:331-334` (`declaration`) y `src/Parser.cpp:383-388` (`statement`).
- **Reproducción:** `fun f() {}` produce `Expect ';' after expression.`; `while (true) {}` produce `Expected expression.` (`while` ni siquiera tiene rama).
- **Causa:** `if (match({TokenType::FUN})) ;` consume el token y continúa con el flujo normal, como si el código siguiente fuera una expresión. Los métodos `forStatement`, `returnStatement`, `funDeclaration` y `classDeclaration` están comentados.
- **Corrección propuesta:** hasta que cada construcción esté implementada, lanzar un `ParseError` explícito ("`fun` aún no está soportado", con línea) en lugar de consumir el token. Después implementar cada una según la hoja de ruta, quitando el `if` vacío correspondiente.

### C-05 · `else if` e `if` sin llaves con `print` o `let` fallan (alta)

- **Ubicación:** `src/Parser.cpp:321-344` y `src/Parser.cpp:379-391`.
- **Reproducción:** `if (false) { print 1; } else if (true) { print 2; }` produce `Expect ';' after expression.` y `Expected expression.`; `let a = 1; if (a) print a;` produce `Expected expression.`.
- **Causa:** `ifStatement`, `printStatement` y `varDeclaration` solo se alcanzan desde `declaration()`. Las ramas de un `if` se parsean con `statement()`, que no conoce `if` (tiene un `if` vacío) ni `print`.
- **Corrección propuesta:** mover `if`, `print` y las futuras sentencias de control a `statement()`, dejando en `declaration()` solo las declaraciones (`let`, `const`, `fun`, `class`). Decidir si `let` puede aparecer como cuerpo de un `if` sin llaves (en la gramática actual, no).

### C-06 · Código de salida 0 y ejecución parcial tras errores (alta)

- **Ubicación:** `src/SourceRunner.cpp:16-37`, `src/Interpreter.cpp:48-61`, `src/Parser.cpp:338-343`.
- **Reproducción:** un archivo con `let a = 1` (sin `;`) imprime el error de parseo y termina con código 0; un archivo con un error de parseo en la línea 2 y `print` válidos después ejecuta las sentencias válidas.
- **Causa:** `Parser::declaration` imprime el error, sincroniza y devuelve `nullptr`; `runSource` siempre devuelve 0 y `Interpreter::interpret` captura cada `RuntimeError` por sentencia y sigue.
- **Corrección propuesta:** que el parser acumule los errores y `runSource` no ejecute nada si hubo alguno (código de salida 65, convención `sysexits`); que un error de ejecución en modo archivo detenga el programa con código 70 y que el REPL conserve el comportamiento de continuar. Convertir `SourceRunner` en el único responsable de informar y de traducir errores a códigos.

### C-07 · Jerarquía de excepciones inconsistente (alta)

- **Ubicación:** `include/errors/*.hpp`, `include/Utils.hpp:23-26`, `src/Interpreter.cpp:56`, `include/Value.hpp` (`asBool`, `asNumber`).
- **Reproducción:** `print "a" * 2;` imprime `Operands must be numbers.` y termina con código 1 (`std::runtime_error`); `print !1;` termina con `[ValueError] Value is not a boolean` y código 1; `print f"{x";` termina con `[FStringError]` y código 1; `print 1 / 0;` solo imprime el error y sigue (`RuntimeError`).
- **Causa:** `ValueError`, `FStringError`, `ParseError` y `RuntimeError` derivan por separado de `std::runtime_error`, y el intérprete solo captura `RuntimeError`.
- **Corrección propuesta:** una clase base `KromaError` con tipo (léxico, sintaxis, ejecución), mensaje y ubicación; `ValueError` y los errores de operandos pasan a ser `RuntimeError` con la ubicación del token. Un único punto de captura en `SourceRunner` y `ReplController`.

### C-08 · Errores sin línea ni columna (alta)

- **Ubicación:** `src/Parser.cpp:255` y `src/Parser.cpp:421-426` (`primary`, `consume`), `src/Interpreter.cpp` (todos los `throw`), `include/Token.hpp` (solo guarda `line_`).
- **Reproducción:** `let a = 1` produce `[Parse Error] Expect ';' after variable declaration.` sin ubicación; solo "Invalid assignment target." incluye `[line N]`.
- **Causa:** `consume` y `primary` lanzan `ParseError(message)` sin token; el intérprete no tiene el token del operador a mano; el `Token` no guarda columna ni desplazamiento.
- **Corrección propuesta:** agregar columna (y longitud) a `Token`; que `consume` y `primary` usen `error(peek(), …)`; pasar el token del operador a los `throw` del intérprete; imprimir `archivo:línea:columna: mensaje` y, si es viable, la línea de código con un marcador. Cubre la prioridad 13 de `TODO.md`.

### C-09 · Veracidad inconsistente (alta)

- **Ubicación:** `src/Interpreter.cpp:176-196` y `src/Interpreter.cpp:302-303` (usan `asBool`), `src/Interpreter.cpp:388-397` (`isTrue`).
- **Reproducción:** `print true and 1;` y `print !1;` lanzan `Value is not a boolean`, mientras que `if (0)` entra en la rama `then`. Además `and` y `or` devuelven el operando (estilo Python), pero solo si el izquierdo es booleano.
- **Causa:** el `if` usa `isTrue` (todo es verdadero salvo `null` y `false`) y los operadores lógicos y `!` exigen un booleano estricto.
- **Corrección propuesta:** una sola función de veracidad en `Value` (`isTruthy`) usada por `if`, `while`, `!`, `and` y `or`. Documentar la regla (propuesta: falsos `false`, `null`; opcionalmente `0`, `""` y `[]`).

### C-16 · Formato de números con `std::to_string` (media)

- **Ubicación:** `src/Value.cpp:59-70`.
- **Reproducción:** `print 0.0000001;` imprime `0`; `print 1.0 / 3;` imprime `0.333333`; un número muy grande se imprime con todos sus dígitos.
- **Causa:** `std::to_string(double)` usa seis decimales fijos y el recorte de ceros es manual.
- **Corrección propuesta:** `std::to_chars` (representación más corta que vuelve al mismo `double`) o `%.15g`; mostrar enteros sin parte decimal. Conviene decidirlo junto con el modelo numérico (entero y flotante) de la fase 0.

### C-17 · Copias de listas en cada acceso (media)

- **Ubicación:** `include/Value.hpp:36` (`const std::vector<Value> asList() const` devuelve por valor), `src/Environment.cpp:60-67` (`get` devuelve copia), `src/Interpreter.cpp:128-162`.
- **Reproducción:** `a[i]` copia la lista completa; un bucle que recorre una lista de `n` elementos cuesta O(n²). `let m = l;` copia la lista (semántica de valor, que quizá no sea la deseada).
- **Causa:** `asList` devuelve una copia y `Value` guarda el vector directamente.
- **Corrección propuesta:** devolver `const std::vector<Value>&`; luego decidir entre semántica de valor y de referencia (por ejemplo `std::shared_ptr<std::vector<Value>>`). Es prerrequisito de `a[i] = v`, diccionarios y objetos.

### C-18 · Índices negativos fuera de rango dan la vuelta (media)

- **Ubicación:** `src/Interpreter.cpp:149-153`.
- **Reproducción:** `print [1,2,3][-4];` imprime `3` y `print [1,2,3][-7];` imprime `3`.
- **Causa:** el índice negativo se reduce con módulo en lugar de sumar `n` y comprobar el rango.
- **Corrección propuesta:** `idx += n` si es negativo y lanzar error si sigue fuera de `[0, n)`. Incluir índice y longitud en el mensaje y crear la excepción específica que pide el `#warning` de `Interpreter.cpp:157`. Agregar pruebas de límites a `tests/src/indexexpr.cpp`.

### C-19 · Rangos grandes sin límite de memoria razonable (media)

- **Ubicación:** `src/Interpreter.cpp:243-258`.
- **Reproducción:** `print 1..40000000;` reserva decenas de millones de `Value` (unos 40 bytes cada uno, más de 1 GB en este caso) y con un límite de memoria de 3 GB termina en `std::bad_alloc`.
- **Causa:** el límite es de 5·10⁷ elementos y el rango se materializa siempre como lista; además el acumulado `x += step` arrastra error de punto flotante en rangos fraccionarios.
- **Corrección propuesta:** bajar el límite o, mejor, representar el rango de forma perezosa (inicio, fin, paso) y materializarlo solo al indexar o imprimir; el `for` de la hoja de ruta lo recorre sin crear la lista. Calcular cada elemento como `start + i * step`.

### C-20 · No se puede redeclarar una variable en el REPL (media)

- **Ubicación:** `src/Environment.cpp:47-55`.
- **Reproducción:** en el REPL, `let a = 1;` y luego `let a = 2;` produce `Variable 'a' ya ha sido declarada en este scope.`.
- **Causa:** `define` rechaza duplicados en el mismo alcance, incluido el global del REPL.
- **Corrección propuesta:** mantener el error en archivos y permitir la redeclaración en el alcance global del REPL (bandera en `Environment` o en `ReplController`).

## Scanner y f-strings

### C-10 · Sin comentarios, `%` ni notación exponencial (media)

- **Ubicación:** `src/Scanner.cpp:128-179`, `src/TokenType.cpp`.
- **Reproducción:** `# nota` y `print 10 % 3;` producen `Unknown token`; `print 1e3;` falla con `Se esperaba ';'`.
- **Corrección propuesta:** comentarios de línea con `#` o `//` (según la decisión de sintaxis) y de bloque; tokens `%`, `+=`, `-=`, etc. si se aceptan; exponentes en `scanNumber`; separadores `_` en números si se desea.

### C-11 · Identificadores con UTF-8 y `char` con signo (media)

- **Ubicación:** `src/Scanner.cpp:27, 132, 145, 157`.
- **Reproducción:** `let año = 1;` produce `Unknown token` por cada byte del carácter.
- **Causa:** `std::isalnum`, `std::isdigit`, `std::isspace` reciben `char` con signo; valores negativos son comportamiento indefinido. Los identificadores quedan limitados a ASCII.
- **Corrección propuesta:** convertir a `unsigned char` antes de llamar a `<cctype>` y decidir si los identificadores admiten bytes UTF-8 (`>= 0x80`) o letras Unicode. Las cadenas ya conservan UTF-8 correctamente.

### C-12 · Errores léxicos impresos y descartados (media)

- **Ubicación:** `src/Scanner.cpp:83, 109, 115, 125, 178`.
- **Reproducción:** `print "abc;` imprime `Unterminated string` desde el scanner y luego un error de parseo secundario.
- **Causa:** el scanner escribe en `std::cerr`, devuelve el flujo parcial de tokens y no informa al llamador.
- **Corrección propuesta:** crear un token de error o lanzar un error léxico con ubicación, recopilarlos y presentarlos por el mismo canal que los demás (ver C-07 y C-08).

### C-13 · F-strings: tokens sobrantes, línea fija y sin escape de llaves (media)

- **Ubicación:** `src/Parser.cpp:164-190`, `src/FStringScanner.cpp`.
- **Reproducción:** `print f"{1 2}";` imprime `1` sin error; las líneas de los tokens internos son siempre 1; no hay forma de escribir una `{` literal.
- **Causa:** el sub-parser llama a `expression()` y no comprueba que haya consumido todos los tokens; `FStringScanner` y `Scanner` parten de la línea 1; no existe `{{`.
- **Corrección propuesta:** exigir fin de entrada tras la expresión, propagar la línea inicial del f-string, aceptar `{{` y `}}`, y convertir `FStringError` en un error de sintaxis con ubicación. Revisar también comillas dentro de la expresión (`f"{d["a"]}"` no es posible hoy porque la cadena termina en la primera comilla).

### C-15 · Referencia a `std::vector<Token>` y `if` con cuerpo vacío (baja)

- **Ubicación:** `include/Parser.hpp:25`, `src/Parser.cpp:331-334, 383-388`.
- **Causa:** `Parser` guarda `const std::vector<Token>&`; si el vector se destruye antes que el parser, la referencia queda colgante. Los `if (match(...)) ;` vacíos generan cinco advertencias `-Wempty-body`.
- **Corrección propuesta:** guardar el vector por valor o por `std::span`, y eliminar los `if` vacíos junto con C-04.

## Parser y AST

### C-14 · Asignación solo a variables; `SetIndexExpr` no compila (alta)

- **Ubicación:** `src/Parser.cpp:48-66`, `include/expressions/SetIndexExpr.hpp:33-38`.
- **Reproducción:** `let b = [1,2]; b[0] = 3;` produce `Invalid assignment target.`.
- **Causa:** `assignment()` solo acepta `VariableExpr` como destino. `SetIndexExpr` usa un literal multicarácter (`'visitor.visit(*this)'`), tiene los accesores `target()` e `index()` intercambiados y no está en ningún visitante.
- **Corrección propuesta:** reescribir `SetIndexExpr`, agregarlo a `ExprVisitor`, `InterpreterVisitor` y `ATSPrinter`, y generarlo en `assignment()` cuando el destino sea un `IndexExpr`. Depende de C-17. La misma estructura sirve luego para `SetExpr` (propiedades).

### C-21 · Cabeceras que no compilan y archivos vacíos (alta)

- **Ubicación:** `include/stmt/FunctionStmt.hpp`, `ClassStmt.hpp`, `ForEachStmt.hpp`, `ForRangeStmt.hpp`, `include/expressions/SetIndexExpr.hpp`; vacíos: `WhileStmt.hpp`, `BreakStmt.hpp`, `ContinueStmt.hpp`, `ImportStmt.hpp`, `ThrowStmt.hpp`.
- **Causa:** errores como `isOperator = false` sin tipo, `unique_ptr` sin `std::`, `override` en la definición fuera de la clase, `visitor.visitForEachStmt()` sin argumento, constructores privados (`class` sin `public:`), `inline std::vector<Token> &…modifiers() const` que devuelve una referencia no constante a un miembro de un método `const`, y falta de `;` o `<ranges>`. Hoy pasan desapercibidos porque nadie los incluye.
- **Corrección propuesta:** completar cada nodo cuando se implemente su función (ver hoja de ruta); mientras tanto, agregar una prueba que incluya todas las cabeceras para detectar roturas, o moverlas fuera de `include/` hasta que estén listas.

### C-22 · `ATSPrinter` incompleto y `-d` sin árbol (media)

- **Ubicación:** `src/ATSPrinter.cpp:150-199`, `include/ATSPrinter.hpp`, `src/SourceRunner.cpp:31-34`.
- **Reproducción:** `kroma -d archivo.kro` imprime los tokens (como números de tipo) pero no el árbol; en el REPL, un `if` o un bloque imprimen `[unimplemented]`.
- **Corrección propuesta:** implementar los `visit*Stmt` restantes, imprimir tipos de token por nombre (hoy `Token::toString` muestra el entero del `enum`), y llamar al printer desde `SourceRunner`. Renombrar `ATSPrinter` a `ASTPrinter` (el nombre actual es un error tipográfico de "AST").

### C-23 · Cuatro lugares que tocar por cada nodo nuevo (media)

- **Ubicación:** `ExprVisitor`, `StmtVisitor`, `InterpreterVisitor`, `ATSPrinter`, `Interpreter`, más `tests/include/Test*Visitor.hpp`.
- **Causa:** cada nodo tiene dos `accept` (texto y evaluación) y los visitantes se declaran por separado; `StmtVisitor` mezcla métodos `const` y no `const` y los de `Stmt` no devuelven valor.
- **Corrección propuesta:** unificar en una sola plantilla de visitante (`Visitor<R>`) o, para un intérprete tree-walking de este tamaño, un único visitante con tipo de retorno genérico; homogeneizar `const`. Conviene hacerlo antes de agregar los ~10 nodos pendientes.

## Errores, cabeceras y código muerto

### C-24 · Mensajes en dos idiomas y prefijos inconsistentes (baja)

- **Ubicación:** `include/errors/*.hpp`, `src/Interpreter.cpp`, `src/Parser.cpp`.
- **Causa:** mezcla de español e inglés dentro del mismo programa; `ValueError` produce `[ValueError]` en `what()` y `[Value Error]` en `message()`.
- **Corrección propuesta:** elegir idioma (decisión de la fase 0) y centralizar los textos en una única clase base de error (C-07).

### C-25 · `ParseError.hpp` y `RuntimeError.hpp` no son autocontenidos (baja)

- **Ubicación:** `include/errors/ParseError.hpp`, `include/errors/RuntimeError.hpp`.
- **Causa:** usan `std::runtime_error`, `std::string` y `std::cerr` sin incluir `<stdexcept>`, `<string>` ni `<iostream>`; compilan solo por el orden de las inclusiones.
- **Corrección propuesta:** agregar las inclusiones y una prueba que compile cada cabecera de forma aislada.

### C-26 · Duplicados y miembros sin uso (baja)

- **Ubicación:** `src/Token.cpp` y `src/IO.cpp` (ambos definen `operator<<(ostream&, const Token&)`; solo `IO.cpp` está en CMake), `FStringScanner::tokens`, `ReplController::error`, `report` y `hadError_`, `Scanner` con `std::list<Token>` que se copia a `vector`, `Interpreter::printVariables`.
- **Corrección propuesta:** conservar una definición del operador, eliminar los miembros sin uso y usar `std::vector` en el scanner.

## CLI y REPL

### C-27 · El REPL no acepta entrada de varias líneas (alta)

- **Ubicación:** `src/REPL.cpp:40-78`, `src/ReplController.cpp:14-58`.
- **Reproducción:** escribir `{` y pulsar Intro produce `Se esperaba '}' para cerrar el bloque.`; no se puede definir un bloque, función o clase en varias líneas.
- **Causa:** cada línea se escanea, parsea y ejecuta por separado.
- **Corrección propuesta:** acumular líneas mientras el parser indique "entrada incompleta" (llaves o paréntesis sin cerrar, cadena abierta) y mostrar un prompt de continuación (`... `). Imprescindible antes de funciones y clases.

### C-28 · Manejador de `SIGINT` no seguro (media)

- **Ubicación:** `src/REPL.cpp:13-22`.
- **Causa:** el manejador usa `std::cout` y funciones de readline, que no son seguras en un manejador de señales; `interrupted` es una variable global con enlace externo; `exit` y `quit` están fijos en el REPL y no son parte del lenguaje.
- **Corrección propuesta:** usar el manejo de señales de readline (`rl_catch_signals`) o una bandera `volatile sig_atomic_t` y actuar fuera del manejador; dejar que `Ctrl+C` cancele la línea actual y `Ctrl+D` salga.

### C-29 · `ArgumentParser` termina el proceso y le faltan opciones (media)

- **Ubicación:** `src/ArgumentParser.cpp:99-114`, `src/main.cpp`.
- **Reproducción:** `kroma --version` se interpreta como nombre de archivo (`Cannot open file: --version`); `kroma a b` imprime la ayuda y falla; no existe `-e` para ejecutar un fragmento, `--` ni `-c`.
- **Causa:** `parse` llama a `std::exit(0)` si se pidió ayuda (no se puede probar sin terminar el proceso); no hay opción de versión; la detección de posicionales usa `names[0][0] != '-'`.
- **Corrección propuesta:** que `parse` devuelva un resultado en lugar de salir; agregar `--version`, `-e/--eval` y el subcomando `run` si se mantiene la especificación (ver C-35).

## Build, infraestructura y pruebas

### C-30 · Catch2 no se obtiene en un clon limpio (alta)

- **Ubicación:** `.gitignore` (excluye `third_party/`), `config/tests.cmake`.
- **Causa:** `third_party/Catch2` existe solo en la máquina del autor y no está declarado como submódulo; `-DBUILD_TESTS=ON` falla en cualquier otro equipo.
- **Corrección propuesta:** usar `FetchContent` con una versión fija de Catch2 v3 (o un submódulo de git) y dejar de ignorar `third_party/` si se opta por el submódulo.

### C-31 · CMake: versión mínima, compilador en macOS, readline y lista de pruebas (media)

- **Ubicación:** `CMakeLists.txt:1`, `config/build.cmake`, `config/mac.cmake`, `config/tests.cmake`.
- **Causa:** `cmake_minimum_required(3.10)` es insuficiente para `CMAKE_CXX_STANDARD 23` (se necesita 3.20); `config/mac.cmake` fija el compilador después de `project()`, por lo que no tiene efecto; `readline` se enlaza sin `find_package` ni comprobación (en macOS exige rutas de Homebrew); `include_directories` es global; `CMAKE_CXX_FLAGS_DEBUG` se sobrescribe y descarta opciones del usuario; las pruebas se listan a mano en `config/tests.cmake`, y un archivo nuevo no se compila si se olvida.
- **Corrección propuesta:** subir la versión mínima, usar `target_include_directories` y `target_compile_features(cxx_std_23)`, buscar readline con `find_library`/`find_package` y fallar con un mensaje claro, quitar o mover la configuración de macOS antes de `project()`, y usar `file(GLOB_RECURSE … CONFIGURE_DEPENDS)` para las pruebas.

### C-32 · `Version.hpp.in` no sustituye mayor, menor ni parche (baja)

- **Ubicación:** `include/Version.hpp.in:6-8`.
- **Reproducción:** `build/debug/include/Version.hpp` contiene `@PROJECT_VERSION_MAJOR @` literalmente.
- **Corrección propuesta:** quitar el espacio antes de la arroba de cierre.

### C-33 · Sin CI, formato automático, sanitizers ni pruebas de extremo a extremo (media)

- **Corrección propuesta:** un flujo de GitHub Actions que compile en `debug` y `release`, ejecute `ctest` y una variante con `-fsanitize=address,undefined`; un `.clang-format` coherente con el estilo actual; y un directorio `tests/e2e/` con pares `programa.kro` y `programa.out` (salida y código de salida esperados) ejecutados por CTest.

### C-34 · Sin cobertura de scanner, parser, intérprete ni errores (alta)

- **Estado:** 49 casos y 221 aserciones, todos pasan; ninguno ejercita el parser ni la tubería completa.
- **Corrección propuesta:** pruebas del scanner (todos los tokens, cadenas, escapes, números, errores), del parser (precedencia, asociatividad, recuperación, errores con ubicación), del intérprete (cada operador y cada tipo de error) y un conjunto de extremo a extremo (C-33). Cada corrección de este catálogo debe llegar con su prueba de regresión.

## Documentación

### C-35 · Especificación, gramática e implementación se contradicen (alta)

- **Ubicación:** `documentation/specification.md`, `documentation/grammar.md`.
- **Causa:** ver la tabla comparativa de [estado-actual.md](estado-actual.md). Sin una sintaxis de referencia es imposible decidir qué es un defecto y qué es una característica.
- **Corrección propuesta:** decidir la sintaxis (fase 0 de la [hoja de ruta](hoja-de-ruta.md)) y reescribir ambos documentos para que describan lo que el intérprete hace, marcando lo planificado en una sección aparte.

### C-36 · Gramática y `TODO.md` desactualizados (media)

- **Causa:** la gramática omite índices, `by`, f-strings y listas con varios elementos, y `TODO.md` mezcla tareas de granularidad muy distinta (la prioridad 7 abarca funciones, closures y llamadas) sin criterios de cierre.
- **Corrección propuesta:** derivar `TODO.md` de la hoja de ruta, con criterios verificables, y consolidar `documentation/` en `docs/`.
