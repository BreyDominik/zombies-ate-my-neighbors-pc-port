# Auditoría de capacidad, estado individual y lógica de compañeros

**Rama:** `docs/four-player-integration-audit`  
**Base de trabajo:** `chore/codespaces-baseline`  
**Referencia de código:** rama `main` de la copia independiente del port.  
**Alcance:** inspección estática de scheduler, creación de páginas, estado WRAM y rutinas de interacción. No se ejecutaron compilaciones, ROM ni pruebas.

## Conclusión ejecutiva

La ampliación a cuatro jugadores tiene dos restricciones estructurales adicionales a la entrada:

1. Cada página de jugador consume presupuesto del scheduler y del censo ponderado de actores.
2. El estado que parece individual en el código está dimensionado, en varios subsistemas, para exactamente dos índices.

La consecuencia es que no debemos reutilizar directamente las tablas heredadas para P3/P4. La solución segura sigue siendo un estado nativo de cuatro jugadores con adaptadores controlados para los dos jugadores SNES originales.

## 1. Presupuesto del scheduler: coste cuantificable

### Hechos observados

- `PAGE_PLAYER_WEIGHT` vale `0x001c` (28).
- `player_page_begin` suma ese peso a `W_SPAWN_LOAD` por cada página de jugador.
- `SPAWN_LOAD_MAX` es `0x008a` (138). La rutina rechaza cuando el censo alcanza ese valor.
- `SPAWN_THREAD_MAX` es `0x0012` (18) hilos vivos. También rechaza al alcanzar ese valor.
- El scheduler mantiene 24 slots.
- `thread_spawn_low` solo busca en los primeros 15 slots; la creación de las páginas de jugador utiliza esta ruta.
- La documentación del scheduler indica que los actores pagan su propio peso al aparecer y lo reembolsan al desaparecer.

### Cálculo de referencia

| Jugadores | Carga de sus páginas | Margen teórico hasta 138 |
|---:|---:|---:|
| 1 | 28 | 110 |
| 2 | 56 | 82 |
| 3 | 84 | 54 |
| 4 | 112 | 26 |

El cálculo es aritmético: número de jugadores multiplicado por 28. No representa una medición de una partida.

### Implicación

Con cuatro páginas de jugador, el margen nominal para los demás actores cae a 26 unidades, frente a 82 con dos jugadores. Como los actores tienen pesos distintos, algunos spawns pueden tener que esperar hasta que se libere carga. El sistema de aparición ya contempla esperas cuando no hay capacidad; aun así, cuatro jugadores pueden alterar densidad, ritmo y concurrencia de enemigos y objetos.

En hilos, cuatro jugadores consumirían cuatro de los 18 hilos permitidos por `spawn_has_room`, dejando hasta 14 para el resto de los procesos vivos bajo ese límite. Además, cuatro páginas ocuparían cuatro de los primeros 15 slots usados por `thread_spawn_low`. No se ha medido todavía qué otras tareas compiten por esos slots en cada escena.

**Decisión técnica:** no elevar los límites 138/18 ni ampliar slots por intuición. Primero medir el pico de carga y ocupación en niveles, jefes, transiciones y escenas con muchos actores. El límite de 24 slots no equivale a capacidad disponible: el juego reserva margen y aplica el censo ponderado.

## 2. Registros de inicio de nivel

### Hechos observados

- `players_begin` itera explícitamente dos índices.
- Para cada jugador activo lee el registro en `LEVEL_RECORDS_BANK + player * 4 + level_record`.
- P1 utiliza `+0x2a/+0x2c`; P2 utiliza `+0x2e/+0x30`.
- `src/assets/level.h` define el registro de nivel con 54 bytes y describe `+0x2a..+0x30` como las dos posiciones iniciales.
- `src/assets/level.c` interpreta los campos posteriores como `song` en `+0x32` y `sample_set` en `+0x34`.
- `LevelHeader` contiene únicamente `start_x1`, `start_y1`, `start_x2` y `start_y2`.

### Conclusión

El formato de encabezado que reconoce el port contiene dos pares de coordenadas de inicio, no cuatro. No hay campos P3/P4 definidos en ese formato. Esto ya no es solo una duda sobre el contenido de la ROM: la estructura del encabezado y el parser documentan expresamente dos posiciones.

**Decisión técnica:** P3/P4 necesitarán puntos de aparición nativos. Las dos posiciones originales se conservarán como anclas. Los nuevos puntos deberán calcularse y validarse contra límites, terreno bloqueado, colisiones y separación mínima; no se fijarán coordenadas arbitrarias ni se copiarán las posiciones sin validación.

## 3. Estado de jugador: qué está duplicado y qué no

### Estado heredado con dos entradas

El mapa de WRAM documenta explícitamente dos bloques o índices en los siguientes subsistemas:

| Sistema | Estructura heredada | Restricción observada |
|---|---|---|
| Salud | `W_PLAYER_HEALTH = 0x1cb8` | Índice de jugador duplicado, dos entradas conocidas |
| Arma seleccionada | `W_PLAYER_WEAPON = 0x1cbc` | Dos entradas |
| Objeto seleccionado | `W_PLAYER_ITEM = 0x1cc0` | Dos entradas |
| Inventario de armas | `0x1ccc`, stride `0x20` | Dos bloques de 14 contadores |
| Inventario de objetos | `0x1d0c`, stride `0x20` | Dos bloques de 12 contadores |
| Vidas | `W_PLAYER_CAPPED_COUNT = 0x1d4c` | Rutinas de inicio, pérdida y límite usan dos índices |
| Puntuación | `W_PLAYER_SCORE = 0x1e72` | Dos contadores BCD de 32 bits |
| Panel HUD | `W_HUD_PANEL_ON = 0x1e88` | Dos lados |

La presencia de direcciones consecutivas no autoriza a extender el índice a 4: otras rutinas pueden interpretar esos bytes como campos diferentes o tablas vecinas.

### Registro de actor y tarea

- `W_PLAYER_A_RECORD` y `W_PLAYER_B_RECORD` guardan dos referencias de actor.
- `W_PLAYER_A_TASK` guarda la tarea del primer jugador.
- La rutina de registro conserva un tratamiento especial para el jugador A.
- Varias rutinas consultan estas referencias directamente, no recorren una colección genérica de jugadores.

**Implicación:** se requiere una tabla nativa `PlayerId -> actor record -> task` para P1–P4. La capa de compatibilidad solo publicará P1/P2 en los campos A/B heredados mientras las rutinas antiguas dependan de ellos.

## 4. Lógica de compañero y selección de objetivo

### Restricción de separación

`step_tether_blocked` identifica si la tarea actual es la del jugador A. Si lo es, consulta el registro B; en cualquier otro caso consulta el registro A.

Esto funciona para dos jugadores. Con cuatro, P3 y P4 no tienen una pareja definida y ambos caerían en la ruta de referencia a A. No representa una política válida de grupo.

### Proximidad de compañero

`partner_near` consulta directamente los registros A y B. No itera por una lista de jugadores. Su semántica actual es de dos participantes.

### IA enemiga y puntería

Las rutinas de selección y alineación de objetivos reconocen identificadores específicos para jugador A y jugador B, además de un identificador de actor adicional. Algunas consultas de enemigos leen directamente los punteros A/B en lugar de recorrer todos los registros.

**Implicación:** ampliar la lista de actores no garantiza que los enemigos detecten, persigan o ataquen a P3/P4. Se necesita una API nativa para:
- enumerar jugadores activos;
- elegir el objetivo válido más cercano;
- calcular distancia y dirección;
- aplicar reglas de prioridad y cambio de objetivo;
- excluir jugadores muertos, ausentes o en estados no interactivos.

La política de objetivo debe ser determinista y no introducir cambios en el comportamiento de los enemigos de la partida original de uno o dos jugadores.

## 5. Rescates y progresión de nivel

El encabezado de `src/port/player_frame.h` documenta `W_RESCUED = 0x1f9c` como un contador de vecinos rescatados por jugador, con una palabra para cada uno. Por tanto, el port ya conserva atribución individual de rescates para P1 y P2.

La progresión del nivel, en cambio, consulta ambas palabras con una operación OR: basta con que uno de los dos jugadores haya rescatado al menos un vecino para que el nivel pueda continuar cuando ya no quedan vecinos pendientes. La misma condición aparece en `player_frame.c` y `mainloop.c`.

**Implicación:** Four Survivors debe conservar un contador de rescates por cada identidad P1–P4 en su estado nativo. El contador heredado de P1/P2 puede seguir alimentando las rutas originales; la condición global de progreso debe consultar el conjunto de cuatro contadores sin confundir atribución individual con condición de finalización.

**Pendiente:** todavía no se ha localizado el escritor exacto que incrementa `W_RESCUED`. Antes de cambiar el evento de rescate hay que identificar qué rutina realiza el incremento y cómo determina el jugador responsable. La lectura por jugador está confirmada; la ruta de escritura y la atribución en el momento del rescate no.

## 6. Inicialización y valores de partida

`players_seed` inicializa dos jugadores y recibe un arreglo `seeded[2]`. Escribe salud, vidas, arma, objeto y parte del inventario. El código contiene un bucle especial en el que el turno del primer jugador también inicializa los kits y disparos del segundo. Además, escribe dos palabras con valor 4 en `W_SEEDED_FOURS`; sus consumidores no están identificados en esta inspección.

**Implicación:** la inicialización nativa de cuatro jugadores debe ser explícita y no reproducir accidentalmente el comportamiento peculiar del bucle heredado. Los valores de inicio actuales pueden servir como referencia funcional, pero no se debe dar por decidido que las reglas de Four Survivors deban conservar exactamente todos esos valores.

## 7. Riesgo de alias y reutilización de memoria

`menus.c` utiliza `W_PLAYERS_CHARACTERS` durante la pantalla previa a la partida para almacenar dos selecciones de personaje; sus rutinas de intercambio y retrato solo recorren los índices 0 y 1. `wram.h` documenta la misma dirección `0x1e84` como `W_SCORE_SLOT_SIDE`, que `score.c` consulta durante la asignación de puntuación en la partida.

Esto es consistente con una reutilización temporal de WRAM entre la selección de personajes y el estado de juego, no evidencia por sí solo una colisión simultánea. El inicio de la partida y el momento exacto en que se reescriben los slots de puntuación deben confirmarse antes de modificar esa región.

**Decisión técnica:** no reservar memoria de WRAM para P3/P4. El estado adicional se alojará inicialmente en estructuras nativas administradas por Four Survivors.

## 8. Arquitectura resultante

La primera integración del motor debe mantener separadas estas capas:

1. **Player Manager:** identidad estable P1–P4 y ciclo de vida.
2. **Player Runtime:** posición, actor, tarea y estado de ejecución de cada jugador.
3. **Player State Store:** salud, vidas, puntuación, armas e inventario por jugador.
4. **Input Manager:** dispositivo y acciones normalizadas por identidad.
5. **Cooperative Logic:** selección de compañero, proximidad, rescates y reglas de grupo.
6. **Compatibility Layer:** proyección limitada de P1/P2 a las referencias A/B.
7. **Capacity Monitor:** carga ponderada, cantidad de hilos y ocupación de slots durante la partida.

La estructura nativa debe ser la fuente de verdad para cuatro jugadores. WRAM se conserva como interfaz heredada y superficie de co-simulación, no como almacenamiento improvisado para los dos jugadores adicionales.

## 9. Puertas de validación antes de tocar el motor

No ampliar aún `players_begin`, `players_seed`, `player_page_records`, `step_tether_blocked`, `partner_near` ni las rutinas de IA. Antes deben completarse:

- Inspección de los registros de inicio en todos los niveles de la ROM de referencia.
- Perfil de carga y número de hilos con uno y dos jugadores, incluyendo escenas de máxima actividad.
- Trazado en la ROM de referencia del escritor del rescate ordinario; ya se distingue de la ruta secundaria de bonificación `$82:D492`.
- Trazado del alias `0x1e84` entre selección de personajes y partida.
- Extracción de las dos posiciones de inicio de los 56 niveles con `zamn_assets` y la ROM local del usuario; el formato solo define dos posiciones por nivel.
- Identificación de las rutinas de IA que leen A/B directamente.
- Definición de una política de grupo y objetivo para cuatro jugadores.
- Pruebas de regresión para el comportamiento original de uno y dos jugadores.

## Estado de ejecución

Auditoría estática y cálculos derivados de constantes documentadas en el código. No se inspeccionó ni distribuyó una ROM; no se midieron cargas reales; no se compiló ni ejecutó el juego. Las conclusiones sobre capacidad son límites aritméticos y riesgos que requieren perfilado en ejecución.
