# Four Survivors: importación del núcleo de gestión de jugadores

## Propósito

Esta rama incorpora al repositorio de la copia independiente del port dos módulos C11 desarrollados y probados inicialmente en el repositorio Zombies Ate My Neighbors: Four Survivors:

- `Player Manager`: identidad estable P1–P4 y ciclo de vida registrado/listo/activo.
- `Player State Store`: puntuación y vidas individuales, con inicialización explícita y protección frente a desbordamientos.
- `Player Gameplay State Store`: salud, selección de arma/objeto, inventarios de 14/12 espacios y contador individual de rescates, sin imponer límites de gameplay.

## Organización

- `src/four_survivors/player_manager.h/.c`
- `src/four_survivors/player_state.h/.c`
- `src/four_survivors/player_gameplay_state.h/.c`
- `tools/test_four_survivors_player_manager.c`
- `tools/test_four_survivors_player_state.c`
- `tools/test_four_survivors_player_gameplay_state.c`

Los módulos se compilan como bibliotecas independientes:
- `zamn_four_survivors_player_manager`
- `zamn_four_survivors_player_state`
- `zamn_four_survivors_player_gameplay_state`

Los ejecutables de prueba son:
- `zamn_test_four_survivors_player_manager`
- `zamn_test_four_survivors_player_state`
- `zamn_test_four_survivors_player_gameplay_state`

## Límite de integración

Esta importación no enlaza todavía las bibliotecas con `zamn_port`, `zamn_cosim_lib`, el frontend SDL ni el núcleo SNES. No cambia el comportamiento de P1/P2, no crea páginas/actores P3/P4, no escribe WRAM, no modifica películas ni amplía los puertos SNES.

El objetivo de esta fase es comprobar que el código modular puede convivir con el sistema de compilación del port sin introducir dependencias en el motor original. La conexión con el runtime requiere una fase posterior y pruebas de regresión.

## Validación prevista

El workflow headless de Linux compila los tres módulos y ejecuta sus tres suites de pruebas sin requerir ROM ni SDL. Esto no equivale a validar gameplay, Windows, frontend SDL, rendimiento ni integración de cuatro jugadores.

## Procedencia y mantenimiento

Los archivos se importan desde los módulos revisados en el repositorio independiente Four Survivors. Los cambios futuros deben mantenerse trazables entre ambos repositorios. Esta rama no modifica el repositorio upstream de moshferatu.
