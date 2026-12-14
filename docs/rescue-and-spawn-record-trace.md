# Trazado de rescates y posiciones iniciales de los niveles

**Rama:** `docs/four-player-integration-audit`  
**Referencia:** rama `main` de la copia independiente del port.  
**Tipo:** auditoría estática de código y formatos. No se inspeccionó una ROM ni se ejecutó el programa.

## 1. Resultado ejecutivo

Se resolvió la estructura de las posiciones iniciales: el formato de registro de nivel que reconoce el port contiene exactamente dos pares de coordenadas de inicio, no cuatro. P3 y P4 no tienen campos de aparición predefinidos en el encabezado de nivel documentado.

En cuanto a los rescates, se confirmó la lectura y el uso de los contadores individuales P1/P2, así como una ruta secundaria que los incrementa como bonificación al alcanzar un umbral de puntuación. No se ha localizado en el código C nativo inspeccionado el incremento que ocurre al rescatar normalmente a un vecino durante el juego. La rutina de colisión de víctimas que sí está portada registra quién reclamó al vecino y cierra su colisión, pero no incrementa esos contadores.

Por tanto, no debe confundirse el incremento de bonificación con el evento ordinario de rescate.

## 2. Contadores de rescate

### 2.1 Lectura y significado

`src/port/player_frame.h` define:

- `W_RESCUED = 0x1f9c`: palabra de rescates del primer jugador.
- `W_RESCUED + 2 = 0x1f9e`: palabra del segundo jugador.

El comentario del encabezado las describe como vecinos rescatados en el nivel, una palabra por jugador.

`src/port/player_frame.c`, en `level_goes_on()`, comprueba:

- si `W_NEIGHBOURS_LEFT` no es cero, el nivel continúa;
- si no quedan vecinos, consulta el OR de las dos palabras de rescate;
- si ambas son cero, se pierde el nivel;
- si cualquiera es distinta de cero, el nivel puede continuar.

Esta rutina decide la progresión global. No incrementa los contadores.

### 2.2 Ruta secundaria de incremento: bonificación por puntuación

`src/port/level_end.h` documenta la rutina `$82:D44E`: cuando la puntuación supera el siguiente umbral de 40.000, el jugador recibe un vecino adicional si el total de los dos jugadores es inferior a diez; de lo contrario recibe una vida.

En `src/port/level_end.c`, el bloque `$82:D492`:
1. Lee `W_AT` para seleccionar el jugador.
2. Incrementa `W_SAVED + W_AT` en una unidad.
3. Incrementa también los contadores de bonificación `0x1d50` y `0x1d52`.

Esto es una ruta de bonificación vinculada al umbral de puntuación y al flujo de vidas, no evidencia del evento de rescate normal. La propia documentación de `level_end.h` la sitúa dentro de la secuencia de vidas por puntuación.

### 2.3 Ajuste de presentación en la pantalla de resultados

La rutina de pantalla posterior al nivel también escribe sobre esos contadores, pero no representa un rescate nuevo:

- `src/port/level_end.h` describe `$82:C068` como la lectura de los vecinos salvados para mostrarlos. Si la suma de ambos jugadores supera diez, se reduce el valor mostrado para cada uno hasta respetar ese límite.
- En `src/port/level_end.c`, el bloque `$82:C093` compara `W_SAVED + W_SAVED_B` con `0x000b`. Cuando el total alcanza ese límite, decrementa el contador del jugador actual en `W_SAVED + c->y` y copia el resultado a `W_SHOWN + c->y`.
- Es una normalización de los valores de la secuencia de resultados, no una prueba de que se haya rescatado a un vecino durante la partida.

Por tanto, las escrituras conocidas de `W_SAVED` en `level_end.c` tienen al menos dos explicaciones distintas: el ajuste de presentación `$82:C093` y la bonificación por puntuación `$82:D492`. Ninguna identifica el escritor ordinario del rescate en tiempo de juego.
### 2.4 Colisión de víctimas

`src/port/collide.c` implementa `victim_collide()`, correspondiente a `$83:A364`. Su comportamiento relevante:
- lee el evento ya registrado para evitar que una víctima sea reclamada dos veces;
- registra el identificador del jugador que reclama a la víctima;
- fija el evento de víctima reclamada;
- desactiva el identificador de colisión de la víctima.

La función no escribe `W_RESCUED`. La ruta `victim_a264_collide()` también registra estados y reclamantes, pero en la inspección realizada tampoco aparece el incremento de los contadores de rescate.

### 2.5 Estado de la localización del escritor

**No localizado todavía:** el escritor del contador para el rescate normal.

La documentación de `docs/wram-map.md` identifica un premio de 1.000 puntos BCD para una víctima rescatada en el caller `$83:A1D5`. Esa referencia es un candidato útil para continuar el trazado del evento y de la atribución del jugador, pero no demuestra que esa misma rutina escriba `$1F9C/$1F9E`.

El port mantiene parte de la lógica de la ROM original sin traducir a C. Por eso, el siguiente paso fiable es seguir la ejecución de la ROM de referencia desde la reclamación de una víctima hasta las escrituras de `$1F9C` y `$1F9E`, utilizando la herramienta de trazado/co-simulación con una ROM compatible suministrada localmente por el usuario.

**Decisión para Four Survivors:** implementar desde el principio un contador nativo de rescates por P1–P4. La capa de compatibilidad debe reflejar P1/P2 en las dos palabras heredadas cuando se ejecute la lógica original. No ampliar `W_RESCUED` escribiendo P3/P4 en direcciones contiguas: el mapa de WRAM no autoriza esa extensión.

## 3. Formato de posiciones iniciales

### 3.1 Estructura del registro

`src/assets/level.h` define:

- `LEVEL_TABLE_ADDR = 0x9f8000`: tabla de registros de nivel.
- `LEVEL_COUNT = 56`: 56 niveles.
- `LEVEL_RECORD_BYTES = 0x36`: tamaño del encabezado de registro.
- Los campos de inicio están documentados en `+0x2a..+0x30) como las posiciones de los dos jugadores.
- `song` ocupa `+0x32) y `sample_set` ocupa `+0x34).

El parser de `src/assets/level.c` asigna expresamente:

| Offset | Campo |
|---|---|
| `+0x2a` | `start_x1` |
| `+0x2c` | `start_y1` |
| `+0x2e` | `start_x2` |
| `+0x30` | `start_y2` |
| `+0x32` | `song` |
| `+0x34` | `sample_set` |

El siguiente campo después de las dos parejas de coordenadas es la música. No existe un tercer ni un cuarto par de coordenadas en este formato de encabezado.

### 3.2 Uso durante el inicio de nivel

`src/port/level_scene.c` implementa `players_begin()` con un bucle de dos jugadores. Para cada uno:
- calcula `LEVEL_RECORDS_BANK + player * 4 + record`;
- lee X en `LEVEL_PLAYER_START_X = 0x2a`;
- lee Y en `LEVEL_PLAYER_START_Y = 0x2c`;
- crea una tarea de jugador.

Así, P1 lee `+0x2a/+0x2c` y P2 lee `+0x2e/+0x30`. `PlayersBegun` también tiene arrays de tamaño dos.

### 3.3 Consecuencia para P3 y P4

No hay coordenadas P3/P4 que podamos recuperar de los campos definidos del registro original. La expansión debe definir puntos de aparición nativos.

Propuesta para el diseño posterior, aún no implementada:
1. Usar las dos posiciones originales como anclas de aparición.
2. Calcular puntos candidatos adicionales mediante desplazamientos controlados o puntos seguros cercanos.
3. Validar cada candidato contra los límites del mapa, terreno bloqueado, colisiones y separación mínima respecto de enemigos, vecinos y otros jugadores.
4. Resolver conflictos de forma determinista, con un orden fijo P1–P4.
5. Si no hay cuatro posiciones válidas, usar una alternativa de respaldo segura o impedir el inicio de esa configuración; nunca colocar jugadores dentro de obstáculos.

Las distancias, desplazamientos y reglas de respaldo deben definirse tras medir mapas reales y probarlos. No se fija aquí ninguna coordenada arbitraria.

## 4. Extracción de los puntos de inicio de los 56 niveles

El propio ejecutable de herramientas del port puede leer la ROM del usuario y mostrar los dos puntos de inicio que reconoce el parser.

Comando individual:

```powershell
.\zamn_assets.exe level "<RUTA_A_TU_ROM>" 1
```

Recorrido de los 56 niveles en PowerShell:

```powershell
1..56 | ForEach-Object {
    .\zamn_assets.exe level "<RUTA_A_TU_ROM>" $_
}
```

El informe muestra las coordenadas de inicio del registro de cada nivel. La ROM se mantiene local y no debe añadirse al repositorio ni compartirse.

Este comando está preparado como procedimiento; no se ejecutó porque no hay una ROM local disponible en el entorno de auditoría.

## 5. Puertas pendientes

1. Obtener, mediante trazado de la ROM de referencia, la escritura del contador durante el rescate ordinario y el origen exacto del ID del jugador reclamante.
2. Separar en el diseño de Four Survivors el rescate normal de la bonificación de vecino adicional por puntuación.
3. Extraer las dos coordenadas de los 56 niveles con `zamn_assets` cuando el usuario disponga de su PC y ROM local.
4. Diseñar y probar el generador nativo de P3/P4 con colisiones y terreno reales.
5. Mantener las dos posiciones y contadores heredados sin alterar la co-simulación de uno y dos jugadores.

## Estado de validación

- Código y formatos inspeccionados estáticamente.
- Confirmado que el encabezado de nivel modelado por el port contiene dos pares de coordenadas de inicio.
- Confirmado que `level_goes_on()` solo lee los contadores de rescate.
- Identificada una ruta secundaria `$82:D492` que incrementa el contador al conceder el vecino adicional por puntuación.
- Identificado el ajuste de presentación `$82:C093`, que puede decrementar `W_SAVED` para limitar a diez los vecinos mostrados en la pantalla de resultados; no es el rescate ordinario.
- No se ha localizado el escritor del rescate ordinario.
- No se inspeccionó una ROM, no se extrajeron coordenadas de los 56 niveles, no se compiló ni se ejecutó el juego.
