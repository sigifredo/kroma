# Análisis y plan de mejoramiento de Kroma

Este directorio contiene el diagnóstico del estado actual de Kroma, el catálogo de defectos detectados y la hoja de ruta para completar el lenguaje. El análisis se hizo sobre el commit `e7fa861` de la rama `devel`, leyendo el código fuente y ejecutando el binario compilado en modo debug (`build/debug/bin/kroma`) y la suite de pruebas (`build/debug/bin/kroma_tests`). No incluye cambios de código.

## Documentos

| Documento | Contenido |
| --- | --- |
| [estado-actual.md](estado-actual.md) | Arquitectura, inventario de módulos, tabla de características del lenguaje, estado de pruebas y de compilación, y comparación entre especificación, gramática e implementación |
| [correcciones.md](correcciones.md) | Catálogo de defectos con identificador, severidad, ubicación, reproducción, causa y corrección propuesta |
| [hoja-de-ruta.md](hoja-de-ruta.md) | Plan por fases para estabilizar el núcleo y agregar lo que falta, con criterios de cierre y relación con `TODO.md` |

## Resumen ejecutivo

Kroma es un intérprete tree-walking escrito en C++23 con la tubería scanner, parser, AST e intérprete, más un REPL con readline y un modo archivo (`kroma archivo.kro`). Hoy ejecuta declaraciones `let` y `const`, aritmética básica, cadenas, f-strings, listas, rangos (`1..10 by 2`), indexación con índices negativos, bloques con alcance léxico y `if` con llaves. Las 49 pruebas unitarias existentes pasan, pero cubren sobre todo nodos del AST aislados: no hay pruebas del scanner, del parser ni del intérprete como tubería completa, y por eso los defectos más graves no han sido detectados.

El proyecto está en fase de prototipo: gran parte del AST (funciones, clases, bucles, retorno, importación) existe solo como declaraciones que no compilan o como archivos vacíos, y el parser descarta silenciosamente esas construcciones.

## Los cinco problemas más graves

1. **`true` y `false` son números.** `print true;` imprime `1` y `if (false) { … }` ejecuta la rama `then`, porque el constructor `Value(bool)` es `explicit` y `LiteralExpr(true)` resuelve a `Value(int)` (C-01).
2. **Los operadores de comparación no existen en el intérprete.** `==`, `!=`, `<`, `<=`, `>` y `>=` se parsean pero fallan con "Unknown binary operator", así que ninguna condición útil funciona (C-02).
3. **Las expresiones agrupadas y las llamadas devuelven texto de relleno.** `print (1+2);` imprime `visitor.visitGroupingExpr(*this)`, y `CallExpr` y `GetExpr` hacen lo mismo (C-03).
4. **El parser ignora `fun`, `class`, `for` y `return`, y rechaza `else if`.** Esas palabras clave se consumen y la construcción se deja sin parsear, lo que provoca cascadas de errores (C-04, C-05).
5. **Manejo de errores incoherente.** Según el tipo de excepción, el error aborta el programa o se imprime y se continúa; el modo archivo termina siempre con código 0 aunque haya errores de parseo o de ejecución, y los errores de parseo no llevan número de línea (C-06, C-07, C-08).

## Decisiones de diseño pendientes

Antes de implementar la hoja de ruta hay que decidir tres cosas, porque condicionan el resto:

1. **Sintaxis definitiva.** `documentation/specification.md` describe una sintaxis (bloques por indentación, `def`, `print(...)`, sin `;`, `kroma run`) distinta de la que implementan el parser y `documentation/grammar.md` (llaves, `fun`, `print` como sentencia, `;` obligatorio, `if (cond)`).
2. **Modelo numérico.** Hoy todo número es `double`; el rango y la indexación ya intentan "parecer enteros". Hay que decidir si habrá enteros reales y cómo se imprimen los decimales.
3. **Semántica de las listas.** Las listas se copian por valor al asignarlas; antes de implementar `a[i] = v` hay que elegir entre semántica de valor y de referencia.
