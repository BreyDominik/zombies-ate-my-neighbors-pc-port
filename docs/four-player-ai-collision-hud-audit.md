# Auditoría ampliada: IA, selección de objetivos, colisiones, puntuación y HUD

**Rama:** `docs/four-player-integration-audit`  
**Referencia de código:** `main` de la copia independiente del port.  
**Alcance:** lectura estática de `martian.c`, `spawnlist.c`, `step.c`, `oam.c`, `score.c`, `menus.c`, `collide.c`, `hud.c`, `page.c`, `level_scene.c` y `player_frame.c`. No se ejecutaron ROM, compilación ni pruebas de runtime.

## 1. Resultado ejecutivo

La auditoría adicional confirma que la restricción de dos jugadores no se limita al inicio de nivel ni a las estructuras WRAM. También está incorporada en la selección de objetivos de enemigos, en el cálculo de proximidad, en el tether, en el reconocimiento de actores por ID de colisión, en la asignación de puntuación y en la composición del HUD.

No es seguro crear dos páginas adicionales y esperar que el resto del motor las reconozca. Four Survivors necesita una capa nativa que enumere jugadores activos y que sustituya, de forma controlada, las consultas A/B de las rutinas que deban admitir cuatro jugadores. La ruta original de uno/dos jugadores debe permanecer intacta.

## 2. IA y selección de objetivos

### 2.1 Martians

En `src/port/martian.c`:

- `find_target()` utiliza `actor_nearest_counted()` para encontrar el actor contabilizado más cercano a la posición del enemigo.
- `a_player_is_near()` utiliza `player_bearing()`, cuya implementación actual consulta las referencias A/B.
- `a_player_is_above()` recorre explícitamente una tabla local de dos direcciones: `W_PLAYER_A_RECORD` y `W_PLAYER_B_RECORD`.
- La lógica de caminar, aproximación, orientación y disparo consume el objetivo y la distancia resultantes.

Esto produce dos clases distintas de dependencia: selección general del actor más cercano y pruebas específicas que preguntan si alguno de los dos jugadores está dentro de un alcance o por encima del enemigo. Resolver solo `actor_nearest_counted()` no basta para que toda la IA considere P3/P4.

### 2.2 Reconocimiento de IDs de actor

En `src/port/oam.c`:

- `actor_nearest_counted()` clasifica IDs concretos como jugador A, jugador B y un ID adicional C.
- `actor_aligned()` acepta explícitamente los IDs de jugador A, jugador B y D; mantiene contadores separados por esas tres clases.
- `player_bearing()` calcula distancias y dirección para las dos referencias heredadas A/B.
- La rutina de obstáculos compara registros contra los punteros A/B para excluirlos de la clasificación de obstáculos.

**Conclusión:** los IDs de colisión no son una enumeración extensible de jugadores. Antes de asignar IDs P3/P4 hay que revisar las tablas de dispatch, las rutinas de alineación y los consumidores de cada ID. No se deben reutilizar C o D como P3/P4: en estas rutinas tienen significados propios.

### 2.3 Política necesaria para Four Survivors

La capa nativa debe proporcionar una consulta común que:

1. Enumere únicamente jugadores registrados, activos y con actor válido.
2. Excluya jugadores muertos, ausentes o en estados no interactivos cuando corresponda.
3. Calcule distancia y dirección usando una métrica definida y consistente.
4. Desempate de manera determinista, por ejemplo mediante orden estable P1–P4.
5. Permita a cada familia de enemigos conservar su regla original cuando solo existan P1/P2.
6. Mantenga separada la selección de «actor más cercano» de la selección de «jugador objetivo».

No debe suponerse que todos los enemigos deban perseguir siempre al jugador más cercano: algunas rutinas actuales prueban condiciones específicas de alcance, alineación o altura.

## 3. Sistema de aparición de actores

En `src/port/spawnlist.c`:

- `spawnlist_frame_supported()` valida que las referencias A y B sean registros legibles.
- `measure()` calcula la distancia de cada punto de aparición mediante `nearest_player_dist()`.
- La selección del punto más cercano se hace respecto de la lógica de proximidad heredada.
- El sistema puede detener temporalmente la aparición cuando `spawn_has_room()` informa que no hay capacidad.

Por tanto, P3/P4 también afectan la distribución espacial de los enemigos: un punto que parece lejano a P1/P2 podría estar junto a P3/P4. Si se habilitan cuatro jugadores, el cálculo de distancia de spawn debe considerar el conjunto de jugadores activos, sin cambiar la política de spawn de la versión original cuando solo hay uno o dos.

La extensión debe conservar la mecánica de descanso por punto, el orden de recorrido de la lista y la espera por falta de capacidad. No debe sustituirse el algoritmo completo por una búsqueda nueva sin pruebas de equivalencia.

## 4. Tether, compañero y restricciones de separación

En `src/port/step.c`:

- `step_tether_blocked()` identifica al jugador A comparando la tarea actual con `W_PLAYER_A_TASK`.
- Si el movimiento corresponde a A, consulta el registro B; en caso contrario, consulta A.
- La rutina también calcula la separación entre los dos registros A/B para decidir si un movimiento debe bloquearse.
- `partner_near()` obtiene directamente los registros A y B y compara proximidad con el jugador consultado.

Este comportamiento no define un grupo de cuatro jugadores. La lógica actual representa una relación de dos participantes, no una regla genérica de tether.

**Decisión de arquitectura:** no convertir automáticamente el tether en una restricción global de los cuatro jugadores. Four Survivors debe definir por separado:
- qué significa estar agrupado para la cámara;
- qué significa estar cerca de un compañero;
- si existe una distancia máxima de separación;
- si el límite se aplica entre cada jugador y el grupo, entre el jugador y el más cercano, o entre extremos del grupo.

La cámara híbrida y el tether son sistemas distintos. Compartir un umbral entre ambos sin justificación podría producir bloqueos de movimiento o divisiones de cámara no deseadas.

## 5. Puntuación y asignación de slots

En `src/port/score.c`:

- `score_slot()` compara el lado contra exactamente dos entradas de `W_SCORE_SLOT_SIDE`.
- Devuelve el slot 0 o 2; de lo contrario devuelve `SCORE_SLOT_NONE`.
- La suma de puntuación escribe en `W_PLAYER_SCORE` o `W_PLAYER_SCORE + 4`, es decir, dos contadores BCD de 32 bits.

En `src/port/collide.c` aparecen otras rutas que vuelven a resolver el slot mediante comparaciones binarias entre los dos lados. No toda la lógica de puntuación pasa necesariamente por una única función genérica.

**Implicación:** la puntuación individual de P1–P4 debe almacenarse en el Player State Store nativo. No se debe ampliar `W_PLAYER_SCORE` con dos contadores contiguos ni ampliar `W_SCORE_SLOT_SIDE` a cuatro entradas sin un mapa de WRAM completo y una auditoría de todos sus consumidores.

La capa de compatibilidad debe traducir P1/P2 a los dos slots originales solo cuando una rutina heredada requiera esa representación. Las puntuaciones de P3/P4 deben permanecer en el estado nativo y utilizar un HUD/scoreboard propio.

## 6. HUD y selección de jugadores

En `src/port/hud.c`:

- `hud_panel()` recibe un lado y consulta `W_HUD_PANEL_ON + side`.
- La rutina de actualización usa `W_PLAYER_SCORE + side * 2`.
- La selección de columna, tabla de tiles y atributos se basa en el lado y en el slot de puntuación.
- `hud_side_blank()` limpia una de dos regiones del tilemap.

En `src/port/menus.c`:

- `has_joined()` consulta `W_HUD_PANEL_ON` mediante un índice de jugador.
- La pantalla de selección/entrada de jugadores consulta dos paneles y la rutina de finalización evalúa el OR de esos dos valores.
- Las rutas de retrato/selección mantienen las estructuras originales de dos jugadores.

El HUD original no es una lista de paneles arbitraria. Tiene dos lados, dos columnas y dos slots de puntuación.

**Implicación:** el HUD de Four Survivors debe ser una capa nativa independiente que reciba snapshots del Player State Store. Puede reutilizar recursos gráficos existentes cuando sus licencias y formatos lo permitan, pero no debe escribir P3/P4 en offsets contiguos de las tablas heredadas. La distribución visual (cuatro esquinas, bandas u otra composición) requiere una decisión de interfaz y validación de legibilidad en las resoluciones admitidas.

## 7. Colisiones y eventos de salida

En `src/port/collide.c` se encontraron dispatchers que reconocen explícitamente los IDs de jugador A/B. Por ejemplo, el handler de salida de nivel ignora cualquier ID que no corresponda a A o B. También existen rutas que derivan el slot de puntuación comparando el lado contra los dos slots heredados.

Esto significa que crear actores visuales P3/P4 no garantiza que puedan:
- activar puertas o salidas;
- reclamar víctimas;
- activar objetos o interruptores;
- recibir premios de puntuación;
- participar en colisiones específicas del jugador.

Cada familia de colisiones debe auditarse por separado. El objetivo no es convertir indiscriminadamente todos los IDs en jugadores: algunos dispatchers esperan IDs concretos de enemigos, objetos o actores especiales.

## 8. Estado individual: contrato propuesto

El Player State Store nativo debe ser la fuente de verdad para los cuatro jugadores. Como mínimo:

| Campo | Cardinalidad | Nota |
|---|---:|---|
| Identidad | 4 | P1–P4, estable durante la partida |
| Salud | 4 | No ampliar directamente WRAM heredada |
| Vidas | 4 | Reglas de pérdida y reaparición independientes |
| Puntuación | 4 | Contadores nativos; formato visual independiente |
| Vecinos rescatados | 4 | Atribución individual; progresión global separada |
| Arma seleccionada | 4 | Incluye estado de ciclo |
| Objeto seleccionado | 4 | Incluye estado de ciclo |
| Inventario de armas | 4 | Mantener límites/reglas como decisión explícita |
| Inventario de objetos | 4 | Mantener límites/reglas como decisión explícita |
| Estado de entrada | 4 | Botones, sticks, acciones y conexión |
| Actor/tarea | 4 | Referencias nativas; adaptador A/B limitado |

Los valores iniciales, máximos y reglas de inventario no se deben copiar como decisiones de diseño sin una revisión de balance. La auditoría solo confirma la forma heredada de dos jugadores.

## 9. Orden de integración recomendado

1. Implementar un registro nativo de jugadores activos y sus referencias actor/tarea.
2. Crear una API común de enumeración y consulta de jugadores.
3. Adaptar primero las consultas de distancia y proximidad con pruebas unitarias aisladas.
4. Adaptar la selección de objetivos de IA y spawnlist sin alterar los caminos de uno/dos jugadores.
5. Auditar y adaptar los dispatchers de colisión por familia de evento.
6. Conectar el Player State Store nativo a los eventos de puntuación, vidas, salud e inventario.
7. Construir HUD de cuatro jugadores y después integrar la cámara híbrida.
8. Validar regresión de uno/dos jugadores y comportamiento de cuatro en runtime.

## 10. Validación y límites

- Hallazgos derivados de lectura estática de los archivos citados.
- No se cambió la lógica del motor.
- No se modificó el formato de ROM, WRAM ni películas.
- No se ejecutaron compilaciones, pruebas automatizadas, ROM ni perfiles de rendimiento.
- Se identificaron en `level_end.c` dos escrituras secundarias de `W_SAVED`: el ajuste de presentación `$82:C093` y la bonificación por puntuación `$82:D492`. Ninguna es el escritor del rescate ordinario; el análisis actualizado está en `docs/rescue-and-spawn-record-trace.md`.
- Las decisiones de cámara, agrupación, tether y presentación del HUD siguen sujetas a validación de diseño y runtime.

