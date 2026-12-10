# Spec: Interfaz TUI y experiencia de usuario

## ADDED Requirements

### Requirement: Tablero TUI 8x8 con información de partida
El sistema SHALL renderizar un tablero 8x8 en terminal con coordenadas A-H/1-8, casillas claras/oscuras, piezas blancas/negras y panel de información.

#### Scenario: Render de partida en curso
- **WHEN** hay una partida activa
- **THEN** se muestra el tablero, el turno actual, estado de jaque (si aplica), modo/dificultad y controles básicos

### Requirement: Selección y resaltado
El sistema SHALL resaltar la pieza seleccionada y los movimientos legales disponibles.

#### Scenario: Selección de pieza
- **WHEN** el usuario selecciona una pieza propia con movimientos legales
- **THEN** la casilla de origen y los destinos legales se resaltan visualmente

### Requirement: Controles de teclado
El sistema SHALL soportar navegación con flechas, selección con Enter, cancelación con Escape y comandos de ayuda/nueva partida/deshacer/menú.

#### Scenario: Cancelar selección
- **WHEN** el usuario presiona Escape durante una selección
- **THEN** la selección se cancela y el tablero vuelve al estado normal

### Requirement: Menú principal
El sistema SHALL ofrecer menú con JcJ, JcC, selección de dificultad y salida.

#### Scenario: Iniciar JcC
- **WHEN** el usuario elige Jugador vs Computadora y selecciona dificultad
- **THEN** inicia una partida en modo PVC con la dificultad elegida

### Requirement: Promoción interactiva
El sistema SHALL permitir elegir la pieza de promoción mediante interfaz.

#### Scenario: Elegir promoción
- **WHEN** un peón alcanza la última fila
- **THEN** se muestra un diálogo/selector para elegir dama, torre, alfil o caballo
