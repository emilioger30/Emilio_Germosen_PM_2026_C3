# Spec: Reglas y lógica de juego

## ADDED Requirements

### Requirement: Representación del tablero y estado inicial
El sistema SHALL mantener un tablero de 8x8 con 32 piezas en posición inicial estándar de ajedrez.

#### Scenario: Posición inicial correcta
- **WHEN** se inicia una nueva partida
- **THEN** las piezas blancas ocupan filas 1-2, las negras filas 7-8, el turno es de blancas, los derechos de enroque están activos, `en_passant` es ninguno y los contadores de jugadas están en 0/1

### Requirement: Movimiento legal por pieza
El sistema SHALL permitir únicamente movimientos legales según el tipo de pieza (peón, caballo, alfil, torre, dama, rey).

#### Scenario: Movimiento válido de caballo
- **WHEN** un caballo blanco en b1 se mueve a c3 en la posición inicial
- **THEN** el movimiento es aceptado y el tablero se actualiza

#### Scenario: Movimiento inválido rechazado
- **WHEN** un jugador intenta mover una pieza a una casilla no permitida por sus reglas
- **THEN** el movimiento es rechazado y el estado no cambia

### Requirement: No dejar al propio rey en jaque
El sistema MUST rechazar cualquier movimiento que deje o mantenga al propio rey en jaque.

#### Scenario: Pieza clavada
- **WHEN** una pieza está clavada al rey y su movimiento expondría al rey a jaque
- **THEN** el movimiento se considera ilegal y no se ejecuta

### Requirement: Jaque, jaque mate y ahogado
El sistema SHALL detectar jaque, jaque mate y ahogado.

#### Scenario: Jaque mate
- **WHEN** el rey del jugador en turno está en jaque y no existe ningún movimiento legal
- **THEN** la partida termina en jaque mate con victoria del oponente

#### Scenario: Ahogado
- **WHEN** el rey del jugador en turno NO está en jaque pero no existe ningún movimiento legal
- **THEN** la partida termina en tablas por ahogado

### Requirement: Enroque
El sistema SHALL soportar enroque corto y largo cumpliendo todas las restricciones oficiales.

#### Scenario: Enroque corto válido
- **WHEN** el rey y la torre de rey no se han movido, las casillas intermedias están vacías, el rey no está en jaque y no pasa ni termina en casilla atacada
- **THEN** el enroque corto se ejecuta moviendo rey y torre correctamente

#### Scenario: Enroque inválido por paso por jaque
- **WHEN** el rey intenta enrocar pasando por una casilla atacada
- **THEN** el enroque es rechazado

### Requirement: Captura al paso
El sistema SHALL soportar captura al paso únicamente en el ply inmediatamente siguiente al avance doble de un peón.

#### Scenario: Captura al paso válida
- **WHEN** un peón avanza dos casillas desde su posición inicial y un peón enemigo puede capturarlo como si hubiera avanzado una
- **THEN** la captura al paso es legal solo en la jugada inmediatamente siguiente y elimina el peón capturado correcto

#### Scenario: Captura al paso expirada
- **WHEN** pasa un ply sin realizar la captura al paso disponible
- **THEN** la captura al paso deja de estar disponible

### Requirement: Promoción de peón
El sistema SHALL promocionar un peón que alcanza la última fila a dama, torre, alfil o caballo.

#### Scenario: Promoción a dama
- **WHEN** un peón blanco llega a la fila 8
- **THEN** el jugador elige una pieza de promoción y el peón se reemplaza por esa pieza

### Requirement: Tablas por material insuficiente
El sistema SHALL detectar tablas por material insuficiente (K vs K, K+B vs K, K+N vs K, K+B vs K+B con alfiles del mismo color).

#### Scenario: Rey contra rey
- **WHEN** solo quedan los dos reyes en el tablero
- **THEN** la partida se declara tablas por material insuficiente

### Requirement: Regla de los 50 movimientos
El sistema SHALL declarar tablas cuando el contador de medio-movimientos alcanza 100 (50 jugadas completas) sin movimiento de peón ni captura.

#### Scenario: Límite de 50 movimientos alcanzado
- **WHEN** se completan 100 plies sin captura ni movimiento de peón
- **THEN** la partida se declara tablas por regla de 50 movimientos

### Requirement: Triple repetición
El sistema SHALL declarar tablas cuando la misma posición se repite tres veces.

#### Scenario: Tercera repetición
- **WHEN** una misma posición (piezas, turno, derechos de enroque y en passant) ocurre por tercera vez
- **THEN** la partida se declara tablas por triple repetición

### Requirement: Historial y deshacer
El sistema SHALL registrar jugadas en SAN y permitir deshacer restaurando el estado completo.

#### Scenario: Deshacer restaura estado
- **WHEN** el usuario solicita deshacer una jugada
- **THEN** el tablero, turno, derechos de enroque, en passant, contadores e historial vuelven al estado anterior
