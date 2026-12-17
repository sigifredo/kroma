# Kroma

![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)

Kroma es un lenguaje de programación pensado para artistas, creadores y desarrolladores que quieren experimentar con medios interactivos y generativos, con una sintaxis pequeña y expresiva inspirada en Python y JavaScript. Hoy es un prototipo: un intérprete escrito en C++23 con un REPL y un modo archivo, con un subconjunto del lenguaje implementado.

## Estado

Funciona:

- Variables `let` y `const` con alcance de bloque.
- Números, cadenas, `null` y listas, con aritmética `+ - * /` y concatenación de cadenas.
- F-strings: `f"Hola, {nombre}"`.
- Rangos inclusivos con paso opcional: `1..10 by 3`.
- Indexación de listas, con índices negativos: `lista[-1]`.
- `if` y `else` con condición entre paréntesis y cuerpo entre llaves.

Aún no funciona o está incompleto: los literales `true` y `false`, las comparaciones, los paréntesis de agrupación, `else if`, las funciones, los bucles, las clases y los módulos. El análisis completo y el plan para resolverlo están en [docs/](docs/README.md).

## Ejemplo

```kroma
let nombre = "mundo";
const factor = 3;

print f"Hola, {nombre}";
print 1..10 by 3;

let lista = [10, 20, 30];
print lista[-1];

{
    let doble = factor * 2;
    print f"El doble es {doble}";
}
```

Al guardarlo como `ejemplo.kro` y ejecutarlo, imprime:

```
Hola, mundo
[1, 4, 7, 10]
30
El doble es 6
```

## Requisitos

- CMake 3.10 o superior.
- Un compilador con soporte de C++23 (GCC o Clang recientes).
- GNU readline y sus cabeceras de desarrollo (por ejemplo, `libreadline-dev` en Debian y Ubuntu).
- Para las pruebas: [Catch2](https://github.com/catchorg/Catch2) v3 en `third_party/Catch2`. Ese directorio no forma parte del repositorio y debe copiarse o clonarse allí.

## Compilación

Los directorios de compilación van dentro de `build/`, uno por modo.

Modo debug (el predeterminado, con `-Wall -Wextra -pedantic`):

```bash
cmake -S . -B build/debug
cmake --build build/debug -j 8
```

Modo release:

```bash
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/release -j 8
```

El ejecutable queda en `build/<modo>/bin/kroma`.

## Uso

Ejecutar un archivo:

```bash
build/debug/bin/kroma ejemplo.kro
```

Abrir el REPL (sin argumentos). Cada línea se evalúa por separado; `exit` o `quit` lo cierran:

```bash
build/debug/bin/kroma
```

Opciones:

| Opción | Descripción |
| --- | --- |
| `filename` | Archivo `.kro` a ejecutar; si se omite, se abre el REPL |
| `-d`, `--debug` | Muestra los tokens y, en el REPL, el árbol sintáctico y las variables |
| `-h`, `--help` | Muestra la ayuda |

## Pruebas

Las pruebas unitarias usan Catch2 v3 y se activan con `BUILD_TESTS`:

```bash
cmake -S . -B build/debug -DBUILD_TESTS=ON
cmake --build build/debug -j 8
build/debug/bin/kroma_tests
```

También se pueden ejecutar con CTest:

```bash
ctest --test-dir build/debug
```

## Estructura del repositorio

| Ruta | Contenido |
| --- | --- |
| `src/`, `include/` | Código del intérprete: scanner, parser, AST (`include/expressions`, `include/stmt`), intérprete, valores, REPL y línea de comandos |
| `tests/` | Pruebas unitarias con Catch2 |
| `config/` | Configuración de CMake (compilación, macOS, pruebas) |
| `documentation/` | Especificación y gramática del lenguaje |
| `docs/` | Análisis del estado actual, catálogo de correcciones y hoja de ruta |
| `TODO.md` | Prioridades de implementación |

## Documentación

- [Análisis y plan de mejoramiento](docs/README.md)
- [Estado actual](docs/estado-actual.md)
- [Catálogo de correcciones](docs/correcciones.md)
- [Hoja de ruta](docs/hoja-de-ruta.md)
- [Especificación del lenguaje](documentation/specification.md) y [gramática](documentation/grammar.md): describen en parte una sintaxis distinta de la implementada; la discrepancia está analizada en [docs/estado-actual.md](docs/estado-actual.md)

## Licencia

MIT. Consulta el archivo [LICENSE](LICENSE).
