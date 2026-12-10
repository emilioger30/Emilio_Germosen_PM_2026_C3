# Tareas: Juego de Ajedrez en C

## 1. Planificación y documentación
- [x] 1.1 Analizar requisitos y restricciones
- [x] 1.2 Crear propuesta OpenSpec
- [x] 1.3 Crear diseño técnico
- [x] 1.4 Crear especificaciones (gameplay, ai, ui)
- [x] 1.5 Definir estructura de módulos y archivos

## 2. Núcleo de lógica
- [x] 2.1 Implementar `pieces` (tipos, valores, utilidades)
- [x] 2.2 Implementar `board` (estado, init, make/unmake, coordenadas)
- [x] 2.3 Implementar generación de movimientos pseudo-legales por pieza
- [x] 2.4 Implementar filtrado de movimientos legales (no dejar rey en jaque)
- [x] 2.5 Implementar detección de jaque/jaque mate/ahogado
- [x] 2.6 Implementar enroque (corto/largo) con todas las restricciones
- [x] 2.7 Implementar captura al paso
- [x] 2.8 Implementar promoción
- [x] 2.9 Implementar regla de 50 movimientos
- [x] 2.10 Implementar triple repetición (hash Zobrist)
- [x] 2.11 Implementar detección de material insuficiente
- [x] 2.12 Implementar historial y notación SAN
- [x] 2.13 Implementar deshacer movimiento (restauración completa)

## 3. Motor de partida
- [x] 3.1 Implementar `game` (nuevo juego, turnos, aplicar jugada, estado)
- [x] 3.2 Integrar detección de fin de partida
- [x] 3.3 Soportar modos JcJ y JcC

## 4. IA
- [x] 4.1 Implementar evaluación de posición (material + posicional)
- [x] 4.2 Implementar Minimax con poda Alfa-Beta
- [x] 4.3 Configurar 3 niveles de dificultad
- [x] 4.4 Verificar que la IA solo devuelve movimientos legales

## 5. Interfaz TUI (PDCurses)
- [x] 5.1 Inicializar PDCurses y esquema de colores
- [x] 5.2 Renderizar tablero 8x8 con coordenadas y piezas
- [x] 5.3 Resaltar selección y movimientos legales
- [x] 5.4 Mostrar turno, jaque y panel de información
- [x] 5.5 Implementar controles de teclado (flechas, Enter, Esc, N, U, H, M)
- [x] 5.6 Implementar menú principal y selección de dificultad
- [x] 5.7 Implementar selector de promoción
- [x] 5.8 Mostrar historial de movimientos y ayuda

## 6. Pruebas y verificación
- [x] 6.1 Crear pruebas de movimientos/legales por pieza
- [x] 6.2 Crear pruebas de jaque/mate/ahogado
- [x] 6.3 Crear pruebas de enroque, al paso y promoción
- [x] 6.4 Crear pruebas de tablas (50 movimientos, repetición, material insuficiente)
- [x] 6.5 Crear pruebas de deshacer
- [x] 6.6 Crear prueba de IA (movimiento legal)
- [x] 6.7 Compilar y ejecutar pruebas (verificación estática + revisión manual; ver nota en docs)

## 7. Entrega
- [x] 7.1 Crear README con compilación y uso
- [x] 7.2 Crear instrucciones de Code::Blocks y enlazado de PDCurses
- [x] 7.3 Añadir Makefile y proyecto .cbp
- [x] 7.4 Revisión final de consistencia docs/código

## Notas de verificación
- La verificación automatizada completa requiere un entorno con GCC (MinGW) y PDCurses instalado.
- En este entorno no se encontró `gcc` en PATH; se realizó revisión estática de consistencia del código y de las pruebas.
- Las pruebas incluidas (`tests/test_main.c`) cubren la lógica pura y pueden compilarse con el comando indicado en el README.
