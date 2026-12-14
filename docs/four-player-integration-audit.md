# Auditoría de integración para cuatro jugadores

**Rama:** `docs/four-player-integration-audit`  
**Base de trabajo:** `chore/codespaces-baseline`  
**Repositorio upstream de referencia:** copia independiente de `moshferatu/zombies-ate-my-neighbors-pc-port`  
**Alcance:** inspección estática del código fuente. No se ejecutó compilación, juego ni pruebas en esta auditoría.

## Conclusión ejecutiva

El port no tiene una única constante que cambiar de 2 a 4. La limitación a dos jugadores está distribuida por varias capas: detección y asignación de mandos, reproducción de entradas, creación de páginas y tareas, tablas de WRAM, registros de colisión, inventarios, HUD, radar, cámara y rutinas que seleccionan explícitamente A/B.

La ampliación debe introducir una identidad lógica de cuatro jugadores en la capa nativa y, a la vez, conservar una capa de compatibilidad para las estructuras originales de dos jugadores. No es seguro ampliar arrays o cambiar índices de forma global sin demostrar primero qué rutinas consumen cada campo.

La arquitectura del Player Manager aislado existente en el repositorio Four Survivors es una base útil para identidad y ciclo de vida, pero todavía no está conectado al motor. Su capacidad de registrar cuatro identidades no demuestra que el port pueda crear, actualizar, dibujar ni mantener cuatro personajes.

## Hallazgos verificados

### 1. Entrada: dos mandos y dos puertos de película

En `src/analysis/movie.h`, `MOVIE_PORTS` define el número de puertos que usan las películas. En `src/pad.h`, `PAD_MAX` se define directamente como `MOVIE_PORTS`.

Consecuencias:
- `PadSet` mantiene exactamente dos dispositivos.
- `pad_poll` devuelve una máscara por puerto.
- `cycle_pressed` también está dimensionado por puerto.
- La lógica de asignación de dispositivos ignora mandos adicionales.
- La reproducción/grabación de películas y las rutas del frontend comparten el límite.

**Implicación:** el Input Manager de cuatro jugadores no debe limitarse a aumentar `PAD_MAX`. Primero debe separar el concepto de dispositivo físico, jugador lógico y puerto heredado de película. Las películas existentes de dos puertos deben seguir siendo compatibles.

### 2. Creación de jugadores al iniciar un nivel

En `src/port/level_scene.c`:
- `players_seed` recorre dos jugadores.
- `players_begin` recorre dos jugadores.
- Cada jugador presente se determina mediante `W_HUD_PANEL_ON` y un desplazamiento de dos bytes.
- El punto de inicio se lee del registro del nivel con `player * 4`.
- Se copian dos identificadores a la página del hilo y se llama a `thread_spawn_low`.

En `src/port/level_scene.h`:
- `PlayersBegun` contiene `playing[2]` y `slot[2]`.
- Las constantes de inicio describen un registro de cuatro bytes por jugador.

**Implicación:** ampliar el bucle a cuatro sin verificar el formato real de los registros de nivel podría leer datos ajenos al registro del personaje. Debe inspeccionarse la ROM de referencia y la tabla de registros antes de definir posiciones de P3/P4. No se presupone que existan cuatro posiciones válidas.

### 3. Creación y registro de páginas de jugador

En `src/port/page.c`:
- `player_page_begin` calcula el lado y activa el panel a partir de `PAGE_DP_SLOT`.
- `player_page_records_supported` rechaza valores de lado y jugador mayores que 2 o impares.
- `player_page_records` escribe el registro del jugador en `W_PLAYER_A_RECORD + player`.
- El primer jugador mantiene una referencia especial de tarea en `W_PLAYER_A_TASK`.
- Los datos de colisión, armas, inventarios y gráficos se inicializan mediante tablas indexadas por jugador o lado.

**Implicación:** la semántica de jugador y la de lado no son intercambiables. El código actual contiene referencias especiales al primer jugador y usa índices de dos jugadores. P3/P4 necesitan registros y tablas propios o una traducción explícita; no se deben mapear silenciosamente a A/B.

### 4. WRAM y estado individual

En `src/port/wram.h`, los datos de jugador existentes incluyen:
- salud y arma seleccionada en direcciones indexadas por jugador;
- objeto seleccionado;
- inventario de armas con dos bloques y stride `0x20`;
- inventario de objetos con dos bloques y stride `0x20`;
- otras estructuras de jugador documentadas como pares.

El diseño del port conserva el mapa de WRAM de SNES byte por byte para que la co-simulación pueda comparar el estado nativo con la ejecución de referencia.

**Implicación:** no ampliar arrays dentro de WRAM heredada ni asignar direcciones libres por intuición. Los estados adicionales de Four Survivors deben vivir primero en estructuras nativas independientes, con adaptadores explícitos hacia A/B cuando una rutina original requiera el formato SNES.

### 5. Scheduler y presupuesto de tareas

En `src/port/thread.h`:
- El scheduler dispone de 24 slots de hilo.
- `thread_spawn_low` busca en los primeros 15 slots.
- La ruta general de creación y `spawn_has_room` aplican límites distintos: hasta 18 hilos vivos y una carga ponderada máxima de 138.

**Implicación:** dos jugadores adicionales consumen tareas persistentes y pueden competir con actores, efectos y tareas del nivel. No basta con comprobar que existen slots libres al inicio. La validación debe medir picos de ocupación y carga durante niveles representativos, incluyendo jefes y escenas con muchos enemigos.

### 6. Cámara

El comentario técnico de `src/port/camera.h` describe `camera_follow` como la rutina que decide el objetivo entre la posición de un jugador, la del otro o el punto medio, y mueve la cámara gradualmente hacia ese objetivo.

**Implicación:** la cámara existente resuelve el caso de dos jugadores. La cámara híbrida de cuatro supervivientes necesita un Camera Manager independiente que calcule agrupación y separación de los cuatro jugadores, con histéresis para evitar alternancias frecuentes. La política de división en dos o cuatro vistas sigue pendiente de validación técnica y visual. No se debe reescribir el streaming del tilemap como primer paso.

### 7. HUD, radar, colisiones y lógica de compañeros

La auditoría previa identificó estructuras explícitas A/B en:
- `src/port/hud.h`: lados de HUD P1/P2.
- `src/port/radar_thread.h`: identidad de jugador usada por el radar.
- `src/port/step.c`: proximidad, jugador compañero y restricciones de separación.
- `src/port/oam.h` y `src/port/oam.c`: selección y ordenamiento de actores con casos A/B.
- `src/port/player_frame.c`: rutinas de rescate que aún requieren trazado semántico completo.
- `src/port/martian.c`, `spawnlist.c` y otras rutinas: decisiones que consultan jugadores concretos.

**Implicación:** estas rutas requieren auditorías focalizadas antes de integrar cuatro jugadores. En especial, proximidad, rescates, selección del jugador más cercano, cámara y HUD no deben resolverse mediante sustituciones mecánicas de índices.

## Plan técnico recomendado

### Fase A — contrato de identidad y compatibilidad

1. Mantener IDs lógicos estables P1–P4.
2. Definir una tabla explícita de correspondencia entre jugador lógico, dispositivo, página/hilo y registro visual.
3. Mantener el camino heredado de dos jugadores como adaptador temporal.
4. No asignar P3/P4 a slots WRAM de A/B.
5. Definir el comportamiento cuando un jugador se incorpora o abandona durante una partida.

### Fase B — entrada independiente

1. Separar dispositivos SDL de los puertos de película SNES.
2. Añadir asignación determinista de hasta cuatro dispositivos a P1–P4.
3. Mantener teclado y mando simultáneos.
4. Conservar grabación y reproducción de películas de dos jugadores.
5. Añadir pruebas de conexión, desconexión, reasignación, ausencia de mando y entradas simultáneas.

### Fase C — ciclo de vida y creación de actores

1. Adaptar Player Manager al ciclo de vida real del nivel.
2. Verificar registros de inicio de nivel antes de habilitar P3/P4.
3. Determinar cómo crear páginas y tareas sin colisionar con el scheduler.
4. Medir la ocupación máxima de tareas y la carga ponderada.
5. Añadir pruebas de inicio, muerte, reaparición, rescate y salida de cada jugador.

### Fase D — estado y sistemas compartidos

1. Mantener salud, vidas, puntuación e inventario en estado nativo por jugador.
2. Crear adaptadores para las rutinas que aún operen sobre A/B.
3. Auditar y ampliar colisiones, selección de compañero, rescates y radar.
4. Implementar HUD de cuatro jugadores sin alterar el formato heredado.
5. Integrar la cámara híbrida tras estabilizar movimiento y posiciones.

### Fase E — validación

- Compilación reproducible en Codespaces.
- Pruebas unitarias de Player Manager e Input Manager.
- Regresión de los caminos originales de uno y dos jugadores.
- Pruebas de cuatro jugadores en mapas pequeños y grandes.
- Pruebas de límites del scheduler, carga de actores y escenas de jefe.
- Co-simulación contra la referencia para los caminos heredados que no deban cambiar.
- Validación manual de cámara, HUD, rescates, radar, audio y desconexión de mandos.

## Criterios para autorizar la primera modificación del motor

No iniciar la expansión de `players_begin`, `players_seed`, `player_page_records` ni las tablas WRAM hasta que se documenten:
- el formato y la cantidad real de registros de inicio de cada nivel;
- el mapa completo de los campos por jugador y sus alias;
- los límites observados del scheduler en escenarios representativos;
- los puntos exactos donde las rutinas A/B se pueden adaptar sin alterar la co-simulación.

## Estado de ejecución

Esta entrega es una auditoría estática basada en los archivos del repositorio y en los hallazgos técnicos documentados previamente. No afirma que el port compile, que las pruebas pasen ni que Four Survivors funcione dentro del juego. Esas comprobaciones requieren ejecutar el entorno y, para la validación integral, disponer de la ROM original local del usuario sin incorporarla al repositorio ni distribuirla.


## Actualización de la auditoría: rescates y puntos de aparición

La inspección de `src/assets/level.h` y `src/assets/level.c` confirma que el encabezado de cada nivel solo define dos pares de coordenadas de inicio: P1 en `+0x2a/+0x2c` y P2 en `+0x2e/+0x30`. Los campos siguientes ya corresponden a música y banco de muestras. P3/P4 necesitarán un sistema de aparición nativo con validación de terreno y colisiones.

Respecto a rescates, `player_frame.c::level_goes_on()` solo consulta los contadores P1/P2. `level_end.c` contiene un incremento secundario en `$82:D492`, ligado a la bonificación que concede un vecino adicional al superar el umbral de puntuación. No es el evento ordinario de rescate. `victim_collide()` registra el reclamante y cierra la colisión, pero no incrementa esos contadores. El escritor ordinario sigue pendiente de trazado en la ROM de referencia.

El procedimiento y los hallazgos completos están en `docs/rescue-and-spawn-record-trace.md`.
