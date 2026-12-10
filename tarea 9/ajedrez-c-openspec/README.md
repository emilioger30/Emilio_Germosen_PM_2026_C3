# Ajedrez en C (TUI con PDCurses)

Juego de ajedrez completo en lenguaje C (C11) con interfaz de texto (TUI) usando **PDCurses** en Windows. Incluye reglas oficiales, modo Jugador vs Jugador y Jugador vs Computadora (Minimax con poda Alfa-Beta).

## Características

- Tablero 8x8 en terminal con coordenadas A-H y 1-8.
- Piezas blancas y negras diferenciadas por color y letra (mayúsculas/minúsculas).
- Resaltado de pieza seleccionada y movimientos legales.
- Turno actual, indicador de jaque y panel de información.
- Reglas oficiales: movimientos legales, jaque, jaque mate, ahogado.
- Reglas especiales: enroque corto/largo, captura al paso, promoción.
- Tablas: material insuficiente, regla de 50 movimientos, triple repetición.
- Historial de jugadas en notación algebraica estándar (SAN).
- Deshacer jugada (en modo vs computadora deshace la jugada del jugador y la respuesta de la IA).
- IA con Minimax + poda Alfa-Beta y 3 dificultades (Fácil/Medio/Difícil).

## Estructura del proyecto

```text
ajedrez-c-openspec/
├── src/
│   ├── main.c          # Punto de entrada
│   ├── board.c/h       # Tablero y estado
│   ├── pieces.c/h      # Tipos y utilidades de piezas
│   ├── moves.c/h       # Generación/validación de movimientos y SAN
│   ├── game.c/h        # Lógica de partida, turnos, fin de juego
│   ├── ai.c/h          # IA Minimax + Alfa-Beta
│   ├── history.c/h     # Historial, SAN y repetición (Zobrist)
│   └── interface.c/h   # Interfaz TUI con PDCurses
├── tests/
│   └── test_main.c     # Pruebas de lógica (sin PDCurses)
├── openspec/
│   ├── config.yaml
│   └── changes/chess-game/
│       ├── proposal.md
│       ├── design.md
│       ├── tasks.md
│       └── specs/
│           ├── gameplay/spec.md
│           ├── ai/spec.md
│           └── ui/spec.md
├── docs/
│   └── build-codeblocks.md
├── ajedrez.cbp         # Proyecto Code::Blocks
├── Makefile
└── README.md
```

## Requisitos

- Windows
- GCC (MinGW) / MinGW-w64
- PDCurses (compilada para Windows console, `wincon`)

## Configuración de PDCurses (Windows / MinGW)

1. Descarga PDCurses desde: https://github.com/wmcbrine/PDCurses
2. Compila la variante `wincon` (consola Windows):
   ```bat
   cd PDCurses\wincon
   mingw32-make -f Makefile
   ```
   Esto genera una librería (por ejemplo `pdcurses.a`).
3. Ubica:
   - Header: `curses.h` (en la raíz de PDCurses o `include/`)
   - Librería: `pdcurses.a` (en `wincon/`)
4. Configura tu compilador/proyecto para incluir la ruta del header y enlazar la librería.

> Nota: Las rutas pueden variar según dónde hayas descargado/compilado PDCurses. En Code::Blocks y en el Makefile debes ajustar esas rutas.

## Compilación con Code::Blocks

Ver guía detallada en [`docs/build-codeblocks.md`](docs/build-codeblocks.md).

Resumen:
- Abrir `ajedrez.cbp`.
- En *Project > Build options* ajustar:
  - *Search directories > Compiler*: ruta a PDCurses (donde está `curses.h`)
  - *Search directories > Linker*: ruta a `wincon`/`lib` (donde está `pdcurses.a`)
- Build & Run.

## Compilación manual (MinGW)

Ejemplo (ajusta `PDCURSES_DIR`):

```bat
mkdir build
gcc -std=c11 -Wall -Wextra -Wpedantic -Isrc -IC:\pdcurses -IC:\pdcurses\wincon -LC:\pdcurses\wincon -o build\ajedrez.exe src\main.c src\board.c src\pieces.c src\moves.c src\game.c src\ai.c src\history.c src\interface.c -lpdcurses
```

Si tu PDCurses se llama distinto (por ejemplo `-lpdcursesw`), cambia el nombre de la librería.

## Ejecutar pruebas (lógica)

Las pruebas no dependen de PDCurses:

```bat
mkdir build
gcc -std=c11 -Wall -Wextra -pedantic -Isrc -o build\tests.exe tests\test_main.c src\board.c src\pieces.c src\moves.c src\history.c src\game.c src\ai.c
build\tests.exe
```

## Controles

- **Flechas**: mover cursor por el tablero
- **Enter**: seleccionar pieza / confirmar movimiento
- **Esc**: cancelar selección
- **U**: deshacer jugada
- **N**: nueva partida
- **H**: ayuda
- **M**: volver al menú principal
- **Q**: salir

## Notas de diseño

- La lógica de ajedrez está separada de la interfaz (PDCurses).
- El motor valida legalidad (no permite dejar al rey en jaque).
- La IA usa Minimax con poda Alfa-Beta y evaluación material + tablas posiciónales simples.
- La detección de triple repetición usa hash Zobrist.

## Limitaciones conocidas

- La interfaz TUI está pensada para consola Windows con tamaño mínimo recomendado de 100x30.
- La IA en nivel difícil (profundidad 4) puede tardar más en posiciones con mucha movilidad.
- La notación SAN cubre los casos usados por el motor (incluye desambiguación, jaque/mate, enroque, promoción y captura al paso).

## OpenSpec

La documentación del proceso está en `openspec/changes/chess-game/`:
- `proposal.md`
- `design.md`
- `tasks.md`
- `specs/` (gameplay, ai, ui)

## Licencia

Proyecto educativo/demostrativo.
