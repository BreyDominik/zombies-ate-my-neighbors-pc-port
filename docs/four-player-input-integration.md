# Diseño de integración del sistema de entrada para cuatro jugadores

**Rama:** `docs/four-player-integration-audit`  
**Base:** `chore/codespaces-baseline`  
**Tipo:** diseño técnico basado en lectura estática de `src/pad.h`, `src/main_sdl.c` y `src/analysis/movie.h`. No contiene implementación ejecutable.

## 1. Diagnóstico del flujo actual

El flujo de entrada del port está construido alrededor de los dos puertos del mando SNES:

1. `PadSet` contiene `Pad pad[PAD_MAX]`.
2. `PAD_MAX` se define como `MOVIE_PORTS`.
3. `MOVIE_PORTS` vale 2 y dimensiona `Movie.track`, `MovieInput.port` y los argumentos de teclado.
4. `pad_open` asigna cada mando físico al primer puerto libre.
5. `pad_poll` produce una máscara de botones por puerto y recoge acciones especiales.
6. `tick_input` combina mando y teclado, procesa ciclos de arma/objeto y twin-stick.
7. Finalmente, `tick_input` escribe los doce botones mediante `snes_setButtonState(snes, p + 1, ...)`.

La reproducción de una película toma una ruta distinta: `movie_apply` escribe los estados de los dos puertos y `tick_input` retorna sin leer mandos.

## 2. Restricción arquitectónica fundamental

El cuarto jugador no puede aparecer simplemente aumentando `MOVIE_PORTS` a 4. Ese valor representa puertos del modelo SNES y está integrado en el formato de películas, el núcleo emulado y las funciones que escriben botones.

El port nativo puede tener cuatro jugadores aunque la máquina SNES de referencia tenga dos puertos. Por tanto, deben coexistir dos dominios:

- **Entrada física/lógica de Four Survivors:** hasta cuatro jugadores, teclado y mandos SDL asignados a P1–P4.
- **Entrada heredada de SNES:** dos puertos, conservados para ROM, películas, co-simulación y rutas de compatibilidad.

Los jugadores P3 y P4 deben recibir sus acciones mediante el sistema nativo de jugadores, no mediante llamadas ficticias a los puertos 3 y 4 del emulador.

## 3. Arquitectura propuesta

### 3.1 Captura de dispositivos

Mantener SDL como capa de descubrimiento y lectura:
- Enumerar hasta cuatro mandos.
- Conservar identificación por instancia SDL para conexión y desconexión.
- No confundir índice de dispositivo con identidad del jugador.
- Mantener la lectura completa por fotograma, que evita botones atascados al desconectar un mando.

### 3.2 Asignación de jugadores

Introducir una tabla independiente:
- `PlayerId`: P1, P2, P3, P4.
- Dispositivo físico asignado, o ninguno.
- Fuente alternativa de teclado.
- Estado de conexión.
- Estado de botones y ejes del fotograma actual y anterior.

La asignación debe ser determinista. La desconexión de un mando debe liberar sus botones sin borrar el estado del jugador ni reasignar automáticamente a otro jugador sin una política explícita.

### 3.3 Normalización de acciones

Normalizar cada fuente a un paquete de entrada lógico por jugador:
- direcciones;
- botones SNES equivalentes;
- ciclo de arma y objeto;
- dirección de apuntado twin-stick;
- acciones de menú que correspondan al jugador.

La captura de mandos no debe invocar directamente funciones del motor. Debe producir datos; una etapa posterior los entrega al jugador lógico correspondiente.

### 3.4 Adaptador heredado P1/P2

Para P1 y P2:
- Combinar teclado y mando de acuerdo con la configuración existente.
- Conservar el camino de dos puertos de `tick_input`.
- Conservar las películas existentes sin cambiar su formato.
- Mantener la ruta `--stock` y el camino nativo sustituto de twin-stick.

Para P3 y P4:
- Entregar la máscara y las acciones al Player Manager/Input Manager nativo.
- No invocar `snes_setButtonState` con números de puerto superiores a 2.
- No ampliar `Movie.track` ni `MovieInput.port` como atajo.

## 4. Twin-stick y acciones especiales

El flujo actual no trata todas las entradas como botones:
- Los sticks de movimiento se convierten en direcciones de ocho sentidos.
- El stick derecho se consulta separadamente mediante `pad_aim`.
- El apuntado se convierte en datos que consumen el camino de la ROM o la rutina nativa sustituida.
- Ciclar armas/objetos se entrega mediante `player_cycle_request`, indexado por el jugador original.
- Los hotkeys se recogen en una ruta distinta de la máscara de botones.

Por ello, el paquete lógico de entrada debe conservar estas categorías separadas. No reducir toda la entrada a una máscara de doce bits: se perderían apuntado, ciclos y acciones de interfaz.

Para P3/P4 se necesita un consumidor nativo equivalente a `player_cycle_request` y al apuntado, indexado por `PlayerId`, no por un índice de puerto SNES.

## 5. Compatibilidad de películas

El formato actual de películas documenta dos flujos independientes y un prefijo `2:` para el segundo controlador. Es un recurso de análisis y regresión del port, no solamente una característica del frontend.

Recomendación:
- Mantener el formato actual de dos jugadores intacto.
- No redefinir `MOVIE_PORTS` para representar la cantidad de jugadores del mod.
- Si en el futuro se necesita grabar cuatro jugadores, diseñar un formato nuevo versionado, por ejemplo una extensión de película de Four Survivors, sin cambiar la interpretación de películas históricas.
- La reproducción de una película heredada debe dejar P3/P4 sin entrada salvo que una extensión explícita indique lo contrario.

## 6. Secuencia de implementación

1. Crear tipos de entrada lógica por jugador sin modificar `pad.h` ni `movie.h`.
2. Añadir pruebas unitarias del mapeo de dispositivos a P1–P4.
3. Añadir pruebas de conexión/desconexión y liberación de botones.
4. Implementar captura SDL para cuatro dispositivos en una capa nueva.
5. Mantener `tick_input` como adaptador de los dos puertos heredados.
6. Conectar P3/P4 al Player Manager solo cuando exista una ruta nativa de actualización de jugador.
7. Integrar apuntado, ciclo de armas/objetos y hotkeys por jugador.
8. Validar que películas de uno y dos jugadores producen exactamente las mismas entradas que antes.

## 7. Pruebas de aceptación

- Un mando asignado a P1 funciona igual que en el port original.
- Dos mandos asignados a P1/P2 mantienen la compatibilidad actual.
- Teclado y mando pueden coexistir sin duplicar ni perder botones.
- Cuatro mandos generan cuatro paquetes de entrada independientes.
- Desconectar un mando libera inmediatamente sus botones.
- La reasignación de un dispositivo no cambia la identidad lógica del jugador de forma implícita.
- Los ciclos de arma/objeto de cada jugador no afectan a otro.
- El twin-stick de cada jugador no contamina la dirección de apuntado de otro.
- Películas heredadas de uno y dos jugadores conservan su resultado.
- Las rutas `--stock` y nativa siguen siendo coherentes para P1/P2.

## 8. Riesgos y dependencias abiertas

- El motor nativo todavía no dispone de un ciclo completo de cuatro jugadores; la entrada por sí sola no hará aparecer P3/P4.
- El mapeo de teclado actual está pensado alrededor de los dos puertos heredados; los controles de P3/P4 requieren configuración explícita.
- Las acciones especiales de arma, objeto, apuntado y radar necesitan consumidores nativos por jugador.
- La conexión de cuatro jugadores aumenta el número de tareas y actores persistentes; debe coordinarse con el análisis del scheduler.
- No se debe alterar el formato de películas ni el núcleo SNES para resolver una necesidad exclusiva del mod.

## Estado

Diseño estático. No se modificó `src/pad.h`, `src/main_sdl.c`, `src/analysis/movie.h` ni el núcleo SNES. No se ejecutaron pruebas ni compilación.
