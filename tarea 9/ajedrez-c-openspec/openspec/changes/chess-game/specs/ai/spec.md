# Spec: Inteligencia artificial

## ADDED Requirements

### Requirement: Algoritmo Minimax con poda Alfa-Beta
El sistema SHALL implementar la IA con Minimax y poda Alfa-Beta.

#### Scenario: Selección de jugada legal
- **WHEN** la IA debe mover en una posición con jugadas legales
- **THEN** devuelve una jugada legal seleccionada mediante Minimax con poda Alfa-Beta

### Requirement: Niveles de dificultad
El sistema SHALL ofrecer al menos 3 niveles de dificultad con distinta profundidad de búsqueda.

#### Scenario: Configuración de dificultad
- **WHEN** el usuario elige dificultad Fácil, Medio o Difícil
- **THEN** la IA ajusta su profundidad (Fácil=1, Medio=2, Difícil=4) y juega en consecuencia

### Requirement: Evaluación de posición
El sistema SHALL evaluar posiciones usando valor material y factores posicionales básicos.

#### Scenario: Preferencia por material
- **WHEN** existe una jugada que gana material sin compensación negativa inmediata dentro del horizonte
- **THEN** la IA la prefiere frente a una jugada equivalente que no gana material

### Requirement: Seguridad y legalidad
La IA MUST generar únicamente movimientos legales y MUST NOT capturar el rey.

#### Scenario: Sin movimientos ilegales
- **WHEN** la IA calcula su jugada
- **THEN** la jugada resultante pertenece a la lista de movimientos legales de la posición actual
