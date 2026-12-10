# Propuesta: Juego de Ajedrez en C con TUI (PDCurses)

## Resumen

Desarrollar un juego de ajedrez completo, funcional y mantenible en lenguaje C (estándar C11), con interfaz de texto (TUI) construida sobre PDCurses para Windows. El proyecto incluye reglas oficiales completas, modo jugador contra jugador y jugador contra computadora con IA Minimax (poda Alfa-Beta) en tres niveles de dificultad, además de historial en notación algebraica estándar (SAN).

## Motivación

El proyecto responde a la necesidad de una aplicación de ajedrez didáctica y robusta que demuestre:
- Diseño modular en C.
- Implementación correcta de reglas complejas (no solo visuales).
- Separación entre lógica de juego e interfaz.
- Uso de una metodología de documentación y planificación (OpenSpec).

## Objetivos

1. Implementar un motor de reglas de ajedrez completo y correcto.
2. Ofrecer una TUI clara con tablero 8x8, coordenadas, colores, resaltado de selección y movimientos legales.
3. Soportar modo JcJ y JcC con IA de 3 niveles (Fácil, Medio, Difícil).
4. Registrar historial de jugadas en SAN y permitir deshacer (cuando aplique).
5. Detectar automáticamente fin de partida: jaque mate, ahogado, tablas por material insuficiente, regla de 50 movimientos y triple repetición.
6. Entregar código compilable en Windows con GCC (MinGW) y proyecto Code::Blocks, con documentación completa.

## Alcance

### Incluido
- Tablero 8x8, 32 piezas iniciales, diferenciación visual blancas/negras.
- Movimiento legal por pieza (rey, dama, torre, alfil, caballo, peón).
- Jaque, jaque mate, ahogado.
- Enroque corto y largo (con todas las restricciones).
- Captura al paso.
- Promoción de peón (a dama, torre, alfil o caballo).
- Detección de tablas: material insuficiente, 50 movimientos, triple repetición.
- Menú principal, pantalla de ayuda, indicador de turno, panel de información.
- IA Minimax con poda Alfa-Beta, evaluación material + posicional básica.
- Historial SAN, deshacer movimiento, nueva partida, volver al menú.
- Pruebas automatizadas de lógica (movimientos/reglas) ejecutables por consola.
- Documentación OpenSpec, README e instrucciones de compilación/Code::Blocks.

### Fuera de alcance
- Juego en red / multijugador online.
- GUI nativa (SDL, Raylib, GTK, Win32 GDI).
- Motor UCI ni compatibilidad con motores externos.
- Base de datos de aperturas o tablebases.
- Reloj de ajedrez con tiempo real (se puede añadir como mejora futura).

## Criterios de aceptación

- El proyecto compila con GCC (MinGW) en Windows usando C11 y enlaza contra PDCurses.
- No se permiten movimientos ilegales ni movimientos que dejen al propio rey en jaque.
- Las reglas especiales (enroque, al paso, promoción) funcionan en situaciones reales de juego.
- La IA realiza movimientos legales y responde dentro de un tiempo razonable por nivel.
- Se detectan correctamente jaque mate, ahogado y las tres tablas requeridas.
- El historial muestra jugadas en SAN y el deshacer restaura el estado completo (tablero, turnos, derechos de enroque, al paso, contadores).
- Las pruebas de lógica pasan sin fallos.
- La documentación OpenSpec (propuesta, diseño, specs, tareas) está completa y en el repositorio.

## Riesgos y mitigaciones

| Riesgo | Impacto | Mitigación |
|---|---|---|
| Errores sutiles en reglas especiales | Alto | Módulo de reglas aislado + pruebas de posiciones límite |
| IA lenta en nivel difícil | Medio | Poda Alfa-Beta, límite de profundidad por nivel, evaluación simple |
| Dependencia de PDCurses en entorno de build | Medio | README con pasos claros; código separado de la UI |
| Desbordes/memoria en C | Alto | Estructuras de tamaño fijo, validación de entradas, revisión de malloc/free |

## Supuestos

- El usuario dispone de Windows con MinGW y PDCurses (o puede instalarlos siguiendo el README).
- La TUI se ejecuta en una consola de tamaño estándar (mínimo 100x30 recomendado).
- La notación SAN se implementa para los movimientos soportados por el motor (cobertura completa de los casos del juego).