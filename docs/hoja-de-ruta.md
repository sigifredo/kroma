# Hoja de ruta

Plan por fases para estabilizar el núcleo de Kroma y agregar lo que falta. Los identificadores `C-xx` remiten a [correcciones.md](correcciones.md) y los `P-n` a las prioridades de `TODO.md`. Cada fase termina con criterios verificables; ninguna fase se da por cerrada sin sus pruebas.

## Principios

1. **Primero lo que da resultados incorrectos.** Un intérprete que imprime `1` por `true` no sirve de base para agregar funciones.
2. **Cada cambio con su prueba.** Las correcciones de [correcciones.md](correcciones.md) deben llegar con una prueba de regresión, preferentemente de extremo a extremo con un `.kro` y su salida esperada.
3. **Una función a la vez, de extremo a extremo.** Cada característica se cierra completa (scanner, parser, AST, intérprete, impresor del AST, prueba, documentación) antes de empezar la siguiente.
4. **Documentar lo que existe, no lo que se desea.** Lo planificado vive en esta hoja de ruta; la especificación y la gramática describen el estado real.

## Resumen

| Fase | Objetivo | Prioridades de `TODO.md` | Correcciones |
| --- | --- | --- | --- |
| 0 | Decisiones de diseño e infraestructura mínima | — | C-30, C-31, C-32, C-33, C-35 |
| 1 | Estabilizar el núcleo existente | P-13 (parcial) | C-01 a C-09, C-15, C-18, C-34 |
| 2 | Control de flujo y datos básicos | P-2, P-3, P-4, P-5, P-6 | C-10, C-11, C-12, C-13, C-14, C-16, C-17, C-19, C-20, C-27 |
| 3 | Funciones y biblioteca estándar mínima | P-7, P-8 | C-03 (llamadas y propiedades), C-04, C-21, C-22, C-23 |
| 4 | Módulos, errores como valor y clases | P-9, P-10, P-11, P-13 | C-07, C-08 (completos) |
| 5 | Medios creativos | P-12 | — |

## Fase 0 · Decisiones de diseño e infraestructura mínima

**Decisiones** (registrar cada una en `docs/decisiones.md` o en la especificación):

1. **Sintaxis definitiva.** Opción recomendada: mantener la que ya implementan el parser y la gramática (llaves, `;`, `fun`, `print` como sentencia, `if (cond)`), porque es lo que existe y está probado, y reescribir `documentation/specification.md` para que coincida. La alternativa (bloques por indentación y sin `;`) obliga a rehacer scanner y parser.
2. **Modelo numérico.** Opciones: mantener solo `double` y mejorar el formato (C-16), o agregar un tipo entero de 64 bits. Para un lenguaje creativo suele bastar `double`; en ese caso, decidir que `print 3.0` muestre `3`.
3. **Semántica de listas y mapas.** Recomendado: referencia compartida (como Python y JavaScript), porque `a[i] = v` sobre una copia sería sorprendente y evita copias O(n) (C-17).
4. **Veracidad.** Qué valores son falsos (C-09). Recomendado: solo `false` y `null`.
5. **Idioma de los mensajes y la documentación.** Español o inglés, pero uno solo (C-24).
6. **Comentarios, operadores y palabras reservadas** que se agregan en la fase 2 (`#` o `//`, `%`, `not`, `in`, `break`, `continue`).

**Infraestructura mínima:**

- Obtener Catch2 con `FetchContent` o submódulo (C-30) y corregir `Version.hpp.in` (C-32).
- Subir `cmake_minimum_required` a 3.20, usar objetivos en lugar de `include_directories` y ordenar `config/*.cmake` (C-31).
- Agregar el directorio `tests/e2e/` con un ejecutor (script de CTest) que compare salida y código de salida (C-33).
- Un flujo de CI con compilación `debug` y `release`, `ctest` y una ejecución con AddressSanitizer y UBSan (C-33).

**Criterios de cierre:** `git clone` seguido de `cmake -S . -B build/debug -DBUILD_TESTS=ON`, `cmake --build build/debug -j 8` y `ctest --test-dir build/debug` funciona en un equipo sin preparación; las decisiones están escritas; la especificación y la gramática no se contradicen con ellas.

## Fase 1 · Estabilizar el núcleo existente

Orden recomendado (cada punto con su prueba de extremo a extremo):

1. `true` y `false` correctos (C-01).
2. Agrupación con paréntesis evaluada (C-03, solo `GroupingExpr`).
3. Operadores de comparación (C-02).
4. Veracidad unificada en `if`, `!`, `and`, `or` (C-09).
5. Mover `if` y `print` a `statement()` y habilitar `else if` (C-05); sustituir los `if` vacíos del parser por errores explícitos "aún no soportado" (C-04 provisional, C-15).
6. Índices negativos con verificación de rango y excepción específica (C-18).
7. Jerarquía de errores unificada con una única clase base y un único punto de captura (C-07).
8. Errores con línea y columna en scanner, parser e intérprete (C-08, P-13 parcial).
9. Código de salida correcto y no ejecutar un programa con errores de sintaxis (C-06).
10. Pruebas de scanner, parser e intérprete (C-34).

**Criterios de cierre:** los cinco problemas críticos del [resumen](README.md) tienen prueba y pasan; `kroma archivo.kro` devuelve 0, 65 o 70 según el caso; todo mensaje de error incluye `archivo:línea:columna`; la compilación debug no produce advertencias salvo las de parámetros sin usar pendientes de la fase 3.

## Fase 2 · Control de flujo y datos básicos

| Orden | Característica | Prioridad | Notas de diseño |
| --- | --- | --- | --- |
| 1 | Comentarios, `%`, exponentes, identificadores UTF-8 | — | C-10, C-11; actualizar la gramática |
| 2 | `while`, `break`, `continue` | P-2 | Mecanismo de salida de bucle: excepciones internas o resultado de ejecución por sentencia; elegir el que también sirva para `return` |
| 3 | `for x in <rango o lista>` | P-3 | Desazucarar a `while` o recorrer de forma nativa; rangos perezosos (C-19) |
| 4 | Referencia compartida para listas (C-17) y `a[i] = v` | P-4 | `SetIndexExpr` reescrito (C-14) |
| 5 | Diccionarios: literal `{}` y acceso `m[clave]` | P-5 | Decidir si `{` al inicio de una sentencia es bloque o mapa; sugerencia: bloque salvo en posición de expresión |
| 6 | Propiedades `a.b` como azúcar de `a["b"]` | P-6 | Implementa `GetExpr` y `SetExpr` para mapas |
| 7 | Salida de números (C-16), errores léxicos y f-strings (C-12, C-13), redeclaración en el REPL (C-20) | — | |
| 8 | REPL de varias líneas | — | C-27; requisito para la fase 3 |

**Criterios de cierre:** un programa de ejemplo con bucles, listas, mapas y f-strings (por ejemplo, una tabla de multiplicar y un conteo de palabras) se ejecuta en un `.kro` de `examples/` con salida verificada en CI.

## Fase 3 · Funciones y biblioteca estándar mínima

1. Limpiar el AST antes de agregar nodos: unificar visitantes (C-23), completar `ATSPrinter` y renombrarlo (C-22) y reparar o eliminar las cabeceras que no compilan (C-21).
2. `fun` con parámetros, `return`, cierres léxicos y llamadas completas (`CallExpr`, `FunctionStmt`, `ReturnStmt`) (P-7). Requiere un tipo `Callable` en `Value` y un `Environment` capturado por la función.
3. Funciones nativas con una interfaz común (`NativeFunction`) y las integradas mínimas: `len`, `type`, `to_string`, `to_number`, `assert`, `range` si procede (P-8). `print` puede seguir siendo sentencia o pasar a función según la decisión de la fase 0.
4. Recursión con límite de profundidad y error claro ("desbordamiento de pila") en lugar de caída del proceso.

**Criterios de cierre:** recursión (factorial, Fibonacci), cierres (contador) y funciones de orden superior se prueban de extremo a extremo; no quedan `#warning` ni advertencias de compilación.

## Fase 4 · Módulos, errores como valor y clases

1. **Módulos** (P-9): `import` de archivos `.kro` con espacio de nombres propio, ruta relativa al archivo, detección de ciclos y caché; el módulo se expone como mapa de símbolos.
2. **Errores como valor** (P-10): `fail`, `try`, `is_error`, `panic`, como en la especificación. Los errores del intérprete (C-07) se convierten en valores de error capturables, con la ubicación de C-08.
3. **Clases** (P-11): `class`, constructor, métodos, `this`, herencia con `super`. Se apoya en mapas, propiedades y cierres.
4. Mensajes de error con fragmento de código y marcador de columna (P-13 completo).

**Criterios de cierre:** una biblioteca pequeña repartida en varios archivos usa clases y manejo de errores y se ejecuta con pruebas de extremo a extremo.

## Fase 5 · Medios creativos

Ítem P-12 de `TODO.md` (canvas y `loop`) y los módulos de la especificación (`sound`, `midi`, `device`, `web`, `ml`, `anim`). Antes de empezar hay que decidir:

- Biblioteca gráfica (SDL, SFML, Raylib u otra) y cómo se enlaza (dependencia opcional detrás de una opción de CMake para que el núcleo siga compilando sin ella).
- Modelo de ejecución: `loop` como bucle de fotogramas con control del intérprete, temporización y entrada de usuario.
- Si "compilar a WebAssembly o binario nativo" (especificación) sigue en el alcance; sería un proyecto aparte.

**Criterio de cierre inicial:** el ejemplo de canvas de la especificación (`canvas(width: 800, height: 600)` y `loop { clear() … circle(…) }`) abre una ventana y dibuja a una cadencia estable.

## Trabajo transversal

- **Documentación:** consolidar `documentation/` dentro de `docs/`, mantener la gramática sincronizada con el parser (C-36) y reemplazar `TODO.md` por esta hoja de ruta con casillas por tarea.
- **Calidad:** `.clang-format`, `clang-tidy` opcional en CI, y compilación con `-Wall -Wextra -Wpedantic -Werror` en CI una vez resueltas las advertencias actuales.
- **Rendimiento:** cuando el lenguaje esté completo, medir antes de optimizar (bucles de 10⁷ iteraciones, recursión, listas grandes). Las mejoras posibles son resolver las variables en el parser (índices de alcance en lugar de búsquedas por nombre), evitar copias de `Value` y, si hace falta, pasar a un compilador a código de bytes.
- **Ejemplos:** directorio `examples/` con programas que sirvan a la vez como documentación y como pruebas de extremo a extremo.
- **Versionado:** etiquetar versiones al cerrar cada fase (`v0.1.0` al cerrar la fase 1, etc.) y mantener un `CHANGELOG.md`.
