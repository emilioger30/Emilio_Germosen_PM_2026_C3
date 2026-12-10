# Diseño técnico: Juego de Ajedrez en C

## 1. Arquitectura general

Arquitectura modular en capas, con separación estricta entre **lógica de juego** e **interfaz TUI**:

```
+---------------------+
|      interface      |  <- PDCurses (TUI), entrada teclado, render
+----------+----------+
           |
+----------v----------+
|        game         |  <- orquestación: turnos, modos, fin de partida
+----+-----------+----+
     |           |
+----v----+ +----v----+ +---------+
|  moves  | | history | |   ai    |
+----+----+ +----+----+ +----+----+
     |           |           |
     +-----+-----+-----------+
           |
     +-----v-----+
     |   board   |  <- estado del tablero
     +-----+-----+
           |
     +-----v-----+
     |  pieces   |  <- tipos/valores/utilidades de piezas
     +-----------+
```

- `board`, `pieces`, `moves`, `history` no dependen de PDCurses.
- `interface` no contiene reglas de ajedrez; solo muestra estado y recoge comandos.
- `ai` usa `moves` para generar/validar y no usa UI.

## 2. Estructuras de datos principales

### 2.1 Piezas
```c
typedef enum { PIECE_NONE=0, PIECE_PAWN, PIECE_KNIGHT, PIECE_BISHOP, PIECE_ROOK, PIECE_QUEEN, PIECE_KING } PieceType;
typedef enum { COLOR_NONE=0, COLOR_WHITE, COLOR_BLACK } Color;

typedef struct {
    PieceType type;
    Color color;
} Piece;
```

### 2.2 Tablero y estado
```c
typedef struct {
    Piece squares[8][8];      // [fila][col], fila 0 = rango 8 (arriba), fila 7 = rango 1
    Color side_to_move;
    bool castle_w_k;          // enroque blanco corto (h1)
    bool castle_w_q;          // enroque blanco largo (a1)
    bool castle_b_k;
    bool castle_b_q;
    int en_passant_col;       // -1 si no hay; columna 0-7 donde se captura al paso
    int en_passant_row;       // fila destino de captura al paso
    int halfmove_clock;       // para regla de 50 movimientos (pliegues)
    int fullmove_number;
} Board;
```

### 2.3 Movimientos
```c
typedef struct {
    int from_row, from_col;
    int to_row, to_col;
    PieceType promotion;      // PIECE_NONE si no es promoción
    PieceType captured;       // tipo capturado (para undo / SAN)
    bool is_en_passant;
    bool is_castling;
    bool is_promotion;
} Move;

typedef struct {
    Move items[256];
    int count;
} MoveList;
```

### 2.4 Historial y undo
```c
typedef struct {
    Move move;
    Piece captured_piece;     // pieza completa capturada (incluye color)
    bool prev_castle_w_k, prev_castle_w_q, prev_castle_b_k, prev_castle_b_q;
    int prev_en_passant_col, prev_en_passant_row;
    int prev_halfmove_clock;
    char san[16];             // notación algebraica
} HistoryEntry;

typedef struct {
    HistoryEntry entries[512];
    int count;
    // para triple repetición: hash de posiciones
    uint64_t position_hashes[512];
    int hash_count;
} History;
```

### 2.5 Partida
```c
typedef enum { MODE_PVP, MODE_PVC } GameMode;
typedef enum { DIFF_EASY=1, DIFF_MEDIUM=2, DIFF_HARD=3 } Difficulty;
typedef enum {
    GAME_RUNNING,
    GAME_CHECKMATE_WHITE_WINS,
    GAME_CHECKMATE_BLACK_WINS,
    GAME_STALEMATE,
    GAME_DRAW_MATERIAL,
    GAME_DRAW_FIFTY,
    GAME_DRAW_REPETITION,
    GAME_RESIGNED
} GameStatus;

typedef struct {
    Board board;
    History history;
    GameMode mode;
    Difficulty difficulty;
    Color human_color;        // en PVC: color del humano
    GameStatus status;
} Game;
```

## 3. Módulos y responsabilidades

### `pieces.c/h`
- Constantes de piezas y colores.
- `piece_char`, `piece_value`, `piece_name`.
- Utilidades: `piece_is_empty`, `piece_color`, `piece_opposite`.

### `board.c/h`
- `board_init_startpos`, `board_copy`.
- `board_get/set`.
- `board_find_king`.
- Conversión coordenadas (`algebraic_to_coord`, `coord_to_algebraic`).
- `board_make_move`, `board_unmake_move` (aplican/revierten estado completo, incluyendo enroque/al paso/contadores).

### `moves.c/h`
- Generación de pseudo-legales por pieza.
- `moves_generate_legal(board, color, out_list)` (filtra los que dejan rey en jaque).
- `moves_is_square_attacked`.
- `moves_is_in_check`, `moves_has_legal_move`.
- Validación: `moves_is_legal(board, move)`.
- Detección de fin: `moves_get_game_status` (mate/ahogado/activa).
- Soporte SAN: `moves_to_san(board, move, out)`.

### `game.c/h`
- Inicialización de partida y menú lógico (nuevo juego, modo, dificultad).
- Aplicar jugada (validar -> ejecutar -> registrar historial -> actualizar estado).
- Deshacer jugada (y en PVC deshacer 2 plies para volver al turno humano).
- Detección de tablas: material insuficiente, 50 movimientos, triple repetición (por hash Zobrist).
- Control de turno alternado.

### `ai.c/h`
- `ai_choose_move(game, out_move)`.
- Minimax con poda Alfa-Beta y profundidad según dificultad.
- Evaluación: material + tablas pieza-cuadro (piece-square tables) simples + bonificación de movilidad pequeña.
- Ordenación básica de movimientos (capturas primero) para mejor poda.
- Sin movimientos aleatorios fuera de un desempate controlado entre jugadas de igual puntuación.

### `history.c/h`
- Push/pop de entradas.
- Generación/almacenamiento de SAN.
- Listado formateado para el panel.
- Cálculo de hash Zobrist de posición (para repetición) y conteo de repeticiones.

### `interface.c/h` (PDCurses)
- Inicialización/fin de curses (`initscr`, `cbreak`, `noecho`, `keypad`, `start_color`).
- Dibujo de tablero, piezas, coordenadas, colores.
- Resaltado de selección y movimientos legales.
- Panel lateral: turno, estado (jaque), modo, dificultad, últimos movimientos.
- Captura de entrada: flechas, Enter, Escape, `N` nueva partida, `U` deshacer, `H` ayuda, `M` menú, `Q` salir.
- Menús: principal, selección de promoción, selección de dificultad.
- Mensajes de fin de partida.

### `main.c`
- Inicializa interfaz.
- Bucle principal: menú -> partida -> resultado -> menú.
- Limpieza final.

## 4. Reglas especiales: decisiones de implementación

- **Enroque**: se permite solo si rey/torre no se han movido, casillas intermedias vacías, rey no está en jaque, no pasa por casilla atacada y no termina en jaque. Se representan derechos con 4 flags.
- **Captura al paso**: al mover peón doble, se registra casilla objetivo; solo válida inmediatamente en el siguiente ply. `board_make_move` elimina el peón capturado.
- **Promoción**: al llegar a última fila se solicita pieza (por defecto dama). El movimiento lleva `promotion`.
- **50 movimientos**: `halfmove_clock` se reinicia en movimiento de peón o captura; se incrementa en otro caso. Tablas al llegar a 100 plies (50 jugadas completas).
- **Triple repetición**: hash Zobrist sobre (piezas, lado, derechos de enroque, columna en passant). Se registra tras cada jugada; si el mismo hash aparece 3 veces -> tablas.
- **Material insuficiente**: se detectan casos: K vs K, K+B vs K, K+N vs K, K+B vs K+B (alfiles mismo color).

## 5. IA: Minimax con poda Alfa-Beta

- **Profundidad por nivel**:
  - Fácil: profundidad 1 (con pequeña aleatoriedad controlada entre mejores 2-3 para variedad, nunca ilegal).
  - Medio: profundidad 2.
  - Difícil: profundidad 4.
- **Evaluación** (desde perspectiva blancas, se invierte para negras):
  - Material: P=100, N=320, B=330, R=500, Q=900, K=20000.
  - Piece-square tables simples para peón/caballo/alfil/torre/rey (fase única, simplificada).
  - Penalización/bono leve por rey en jaque y movilidad (número de movimientos legales, pequeño).
- **Poda**: Alfa-Beta estándar.
- **Ordenación**: capturas (MVV-LVA simple) antes que movimientos silenciosos.
- **Condición terminal**: mate (±100000 +/- profundidad para preferir mates rápidos), ahogado/tablas (0).

## 6. Notación SAN

`moves_to_san` genera:
- Peón: `e4`, captura `exd5`, promoción `e8=Q`, captura+promo `exd8=Q`.
- Piezas: `Nf3`, `Bb5+`, `Qxh7#`.
- Enroque: `O-O` / `O-O-O`.
- Desambiguación por columna/fila cuando dos piezas iguales pueden ir al mismo destino.
- Sufijos `+` (jaque) y `#` (mate) se calculan tras aplicar el movimiento.

## 7. Manejo de errores y seguridad

- Sin `gets`; entrada por `getch`/teclas de curses.
- Validación de índices antes de acceder a `squares[row][col]`.
- Arrays de tamaño fijo para listas de movimientos e historial (con comprobación de límites).
- `board_make_move`/`unmake_move` simétricos para no corromper estado.
- Memoria dinámica: no necesaria para el estado principal (estructuras fijas); si se usa, se libera en salida.
- Mensajes de error claros en UI (no crash).

## 8. Compilación

- **Makefile** (MinGW): `gcc -std=c11 -Wall -Wextra -Wpedantic -Iinclude -Isrc -o build/ajedrez.exe src/*.c -lpdcurses`
- **Code::Blocks**: proyecto `.cbp` con fuentes en `src/`, include path `src/`, linker `pdcurses` (o `pdcursesw`), búsqueda de lib en ruta configurable.
- Pruebas: `gcc -std=c11 -Wall -Wextra -Isrc -o build/tests.exe tests/test_main.c src/board.c src/pieces.c src/moves.c src/history.c src/game.c src/ai.c -lpdcurses` (o pruebas de lógica enlazando solo módulos de lógica; las pruebas de lógica no enlazan PDCurses).

## 9. Estrategia de pruebas

- Pruebas de consola (`tests/test_main.c`) que ejercitan la lógica pura:
  - generación de movimientos iniciales (20 movimientos).
  - movimientos legales/ilegales por pieza.
  - jaque, jaque mate (mate del pastor, mate del loco), ahogado.
  - enroque (permitido/denegado por paso por jaque, pieza en medio, rey movido).
  - captura al paso (válida solo inmediatamente).
  - promoción.
  - deshacer restaura estado.
  - material insuficiente.
  - 50 movimientos (contador).
  - triple repetición (por repetición de posiciones).
  - IA devuelve movimiento legal en posición inicial y no captura rey.
- Las pruebas no dependen de PDCurses, lo que permite ejecutarlas en CI/local sin la lib.

## 10. Decisiones técnicas

- **PDCurses**: seleccionada por requisito; se usa en modo wide/UTF-8 opcional no requerido, pero por defecto ASCII/ACS para máxima compatibilidad en consola Windows.
- **Representación del tablero**: matriz 8x8 (simple, clara, suficiente; bitboards serían sobreingeniería).
- **Zobrist hashing**: para triple repetición; tabla inicializada con seed determinista.
- **Sin variables globales**: el estado se pasa por punteros (`Game*`, `Board*`).
- **C11**: uso de `<stdbool.h>`, `<stdint.h>`, `<stddef.h>`.
