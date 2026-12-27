# Zombies Ate My Neighbors: Four Survivors
## Documento maestro del proyecto

> Documento de continuidad. Su objetivo es permitir que el proyecto pueda retomarse desde otra conversación, cuenta o herramienta de IA sin depender del historial de ChatGPT.
>
> **Estado de verificación:** este documento consolida el contexto de trabajo disponible al 27 de diciembre de 2026. Los datos sobre ramas, PR y pruebas son una fotografía histórica y deben verificarse contra GitHub antes de tomar decisiones técnicas. No se afirma que todos esos estados sigan vigentes.

---

## 1. Identidad y propósito

**Nombre:** Zombies Ate My Neighbors: Four Survivors  
**Repositorio de trabajo:** [BreyDominik/zombies-ate-my-neighbors-pc-port](https://github.com/BreyDominik/zombies-ate-my-neighbors-pc-port)  
**Proyecto base:** port nativo para PC de *Zombies Ate My Neighbors* realizado por moshferatu.

Four Survivors es una extensión independiente cuyo objetivo principal es incorporar cooperativo local para cuatro jugadores al port de PC, preservando la experiencia y el funcionamiento originales.

La idea nació del interés del responsable del proyecto por ampliar el port. Durante un tiempo pareció inviable; las herramientas de desarrollo asistidas por IA han permitido reconsiderarla y comenzar a materializarla.

## 2. Autorización del autor del port

Se solicitó a moshferatu permiso para modificar, publicar y distribuir el código fuente modificado y las compilaciones derivadas.

La autorización quedó documentada de dos maneras:

1. En el hilo de GitHub, moshferatu respondió **“Of course!”** a la solicitud explícita de permiso.
2. En una respuesta posterior, precisó: **“You can modify, publish and distribute the modified source code and builds.”**

La captura de la respuesta del hilo debe conservarse también fuera de ChatGPT como respaldo documental. Esta autorización se refiere al código fuente y las compilaciones modificadas del port. **No concede derechos sobre la ROM original ni autoriza a distribuirla.**

Al publicar, mantener la atribución al autor original y conservar los avisos de copyright y licencia aplicables. Antes de cada distribución, revisar la licencia y los avisos presentes en la versión concreta del repositorio; el consentimiento del autor no debe interpretarse como sustituto de esos requisitos ni como autorización sobre materiales de terceros.

## 3. Objetivo funcional

### Objetivo principal
Implementar una experiencia cooperativa local de hasta cuatro jugadores.

### Requisitos acordados
- Cuatro jugadores locales.
- Cámara híbrida: compartida cuando los jugadores permanecen agrupados y dividida cuando se separan.
- Puntuación individual.
- Vidas individuales.
- Preservar la esencia del juego original: ritmo, jugabilidad, enemigos, escenarios e identidad visual.
- Mantener intacta la compatibilidad y el funcionamiento originales de P1 y P2.
- Incorporar P3 y P4 mediante una ruta nativa y segura, no mediante una ampliación improvisada de estructuras heredadas de dos jugadores.

### Posibles ampliaciones futuras
- Adaptación a dispositivos móviles.
- Multijugador en línea.

Estas ampliaciones no deben desplazar el objetivo prioritario: lograr primero una implementación local de cuatro jugadores estable y verificable.

## 4. Principios técnicos no negociables

1. **Compatibilidad hacia atrás:** el juego original de uno y dos jugadores debe seguir funcionando.
2. **Aislamiento:** no asignar P3/P4 a estructuras, índices o registros heredados de P1/P2 sin demostrar que es seguro.
3. **Cambios incrementales:** cada etapa debe compilar y contar con pruebas adecuadas antes de avanzar.
4. **Evidencia:** distinguir entre código implementado, pruebas unitarias, compilación, integración real y funcionamiento dentro del juego.
5. **No inventar datos:** no asumir direcciones de memoria, tamaños de WRAM, índices, capacidades de registros ni comportamiento del motor sin evidencia en el código o pruebas.
6. **Separación de responsabilidades:** conservar el código original y aislar la nueva lógica de Four Survivors.
7. **Trazabilidad:** documentar decisiones, archivos modificados, pruebas ejecutadas y limitaciones conocidas.

## 5. Arquitectura y áreas de trabajo

El trabajo previo identificó o desarrolló módulos independientes para:
- Gestión y ciclo de vida de jugadores.
- Estado de sesión.
- Salud, vidas, puntuación e inventario.
- Sistema de entradas.
- Adaptación de controles heredados P1/P2.
- Selección de personajes.
- Registro de jugadores en runtime.
- Preparación de actores y recursos.
- Cámara.
- HUD.
- Asignación de registros de actores.
- Aparición segura de jugadores.
- Bootstrap de la sesión Four Survivors.

Los nombres de componentes mencionados durante el trabajo incluyen:
- `FourSurvivorsSession`
- `PlayerRuntimeRegistry`
- `PlayerRuntimeBootstrap`

La existencia, ubicación y estado actual de cada módulo deben confirmarse inspeccionando la rama activa; esta lista registra el trabajo reportado, no sustituye una auditoría del código.

## 6. Bloqueo técnico central: creación nativa de P3 y P4

La infraestructura lógica de cuatro jugadores no equivale a tener cuatro personajes jugables dentro del motor.

La auditoría previa señaló que el motor original contiene rutas específicas para dos jugadores. Entre los puntos identificados se encuentran:

- `players_seed()`: recorrido explícito de dos jugadores.
- `players_begin()`: inicialización limitada al modelo original de dos jugadores.
- `player_page_begin()` y `player_page_records()`: inicialización y consulta de páginas/registros con supuestos heredados.
- `player_page_records_supported()`: validaciones ligadas a índices de jugador heredados.
- `thread_spawn_low()` y `thread_begin_in()`: creación y asignación de hilos.
- `record_begin()` y `actor_slot_alloc()`: creación y asignación de registros/slots de actores.

También deben estudiarse las dependencias entre:
- Páginas de jugador.
- Registros de actor.
- Hilos y slots.
- Gráficos y tablas de gráficos.
- Colisiones.
- Armas e inventarios.
- ROM, WRAM y datos de nivel.
- Inicialización, actualización y destrucción de jugadores.

**No basta con conectar cuatro mandos ni con cambiar un límite de 2 a 4.** Es necesario demostrar que P3/P4 disponen de recursos y rutas de ejecución válidas durante todo su ciclo de vida, sin corromper el estado de P1/P2.

## 7. Archivos investigados

En la auditoría previa se inspeccionaron estos archivos:

- `src/port/begin.c`
- `src/port/thread.c`
- `src/port/player.c`
- `src/port/level_scene.c`
- `src/port/page.c`
- `src/port/player_frame.c`
- `src/port/page.h`
- `src/port/player.h`
- `src/four_survivors/player_manager.c`
- `src/four_survivors/player_state.c`
- `CMakeLists.txt`
- `.github/workflows/headless-baseline.yml`

La próxima auditoría debe volver a leer estos archivos en la rama vigente y citar rutas y líneas actuales. No confiar en números de línea de sesiones anteriores.

## 8. Historial de ramas y pull requests registrado

La última fotografía de trabajo disponible describía esta cadena principal:

| PR | Título | Rama | Base | Estado registrado |
|---|---|---|---|---|
| #3 | Prepare reproducible headless development baseline | `chore/codespaces-baseline` | `main` | Abierto, borrador |
| #4 | Import isolated Four Survivors player core modules | `feat/four-survivors-core-import` | `chore/codespaces-baseline` | Abierto, borrador |
| #5 | Import backend-neutral Four Survivors input core | `feat/four-survivors-input-import` | `feat/four-survivors-core-import` | Abierto, borrador |
| #6 | Add explicit P1/P2 legacy compatibility adapter | `feat/four-survivors-legacy-adapter` | `feat/four-survivors-input-import` | Abierto, borrador |
| #7 | Compose Four Survivors player, state and input modules | `feat/four-survivors-session-core` | `feat/four-survivors-legacy-adapter` | Abierto, borrador |
| #1 | Document four-player integration constraints and migration plan | `docs/four-player-integration-audit` | `chore/codespaces-baseline` | Abierto, borrador |
| #2 | Add isolated native four-player runtime foundation | `feat/four-player-native-foundation` | `docs/four-player-integration-audit` | Abierto, borrador |

**Advertencia:** esta tabla no es un estado actual confirmado. Antes de continuar, consultar en GitHub los PR, sus ramas base, sus commits, revisiones, checks y posibles fusiones.

La línea principal coherente identificada era PR #3 → #4 → #5 → #6 → #7. Los PR #1 y #2 formaban una línea separada de documentación/arquitectura y contenían versiones previas de componentes como `player_manager` y `player_state`, con interfaces diferentes a las de la línea principal. No fusionar ni combinar ambas líneas indiscriminadamente: comparar sus cambios y rescatar únicamente lo que aporte valor sin duplicar ni contradecir la arquitectura vigente.

En una ejecución anterior se reportaron checks satisfactorios para PR #7 y una compilación de cientos de pasos. Esos resultados son históricos y **no deben presentarse como checks actuales** sin consultar GitHub Actions.

## 9. Herramientas y flujo de trabajo

### GitHub
Repositorio central para código, ramas, commits, pull requests, revisiones, documentación y pruebas automatizadas.

### GitHub Codespaces
Entorno de desarrollo en la nube para inspeccionar y editar el proyecto, compilar y ejecutar pruebas. El usuario había considerado configurarlo desde una PC; no consta en este documento que ya lo haya hecho.

### Codex u otro agente de programación
Puede encargarse de tareas de implementación acotadas, con instrucciones explícitas, pruebas y revisión. No permitir que varios agentes modifiquen simultáneamente los mismos archivos o ramas. Asignar ramas o workspaces separados y revisar cada cambio antes de integrarlo.

### Distribución de responsabilidades sugerida
- ChatGPT: coordinación técnica, análisis, planificación, documentación y revisión crítica.
- Codespaces: entorno reproducible de desarrollo.
- Codex: implementación de tareas concretas y verificables.
- GitHub: historial, colaboración, revisión y validación.

No asumir que una herramienta o función está disponible en la cuenta del usuario sin comprobarlo.

## 10. Próxima tarea técnica prioritaria

Realizar una **auditoría técnica de la integración nativa de P3 y P4**, primero sin modificar archivos.

Investigar el recorrido completo de creación, inicialización, actualización y destrucción de P1/P2, y determinar qué recursos necesita cada jugador para funcionar. Examinar especialmente:

- `players_begin`
- `players_seed`
- `player_page_begin`
- `player_page_records`
- `thread_spawn_low`
- `thread_begin_in`
- `record_begin`
- `actor_slot_alloc`

Entregable esperado:
1. Diagrama del ciclo de vida de un jugador.
2. Inventario de estructuras, páginas, registros, hilos y recursos requeridos.
3. Separación entre el camino heredado de P1/P2 y la ruta propuesta para P3/P4.
4. Dependencias de ROM/WRAM y límites demostrados por el código.
5. Bloqueos confirmados y cuestiones aún no demostradas.
6. Plan de implementación incremental.
7. Pruebas concretas para cada etapa.
8. Identificación del primer cambio pequeño y seguro.

No modificar archivos, crear commits ni abrir PR durante esta auditoría inicial. No ampliar arbitrariamente WRAM, inventar direcciones ni considerar tests unitarios aislados como prueba de funcionamiento real dentro del juego.

## 11. Instrucción reutilizable para retomar el proyecto con una IA

Copia este texto al iniciar una nueva conversación o al trabajar con otro agente:

> Estoy desarrollando **Zombies Ate My Neighbors: Four Survivors**, una extensión independiente de cuatro jugadores cooperativos locales para el port nativo de PC de *Zombies Ate My Neighbors* realizado por moshferatu.
>
> El repositorio es https://github.com/BreyDominik/zombies-ate-my-neighbors-pc-port. Lee primero el documento `docs/FOUR_SURVIVORS_MASTER.md` y verifica el estado real de GitHub antes de proponer o realizar cambios.
>
> El autor del port autorizó expresamente modificar, publicar y distribuir el código fuente modificado y las compilaciones derivadas. Deben conservarse la atribución y los avisos/licencias aplicables. Esta autorización no permite distribuir la ROM original.
>
> El objetivo prioritario es cooperativo local para cuatro jugadores, cámara híbrida compartida/dividida, puntuación y vidas individuales, preservando la jugabilidad original y la compatibilidad de P1/P2.
>
> No confundas infraestructura lógica de cuatro jugadores con integración funcional dentro del motor. La principal dificultad es la ruta nativa de creación y ciclo de vida de P3/P4, ya que el motor original contiene supuestos específicos para dos jugadores.
>
> Trabaja con precisión: inspecciona código real, cita archivos y líneas, distingue hechos comprobados de hipótesis y no inventes direcciones, tamaños de memoria ni capacidades. Avanza de forma incremental, conserva intacto el funcionamiento original y ejecuta pruebas adecuadas. No hagas cambios destructivos ni fusiones ramas sin analizar sus diferencias.
>
> Antes de implementar, informa el estado actual de ramas, PR y checks. Si la tarea solicitada es una auditoría, no modifiques archivos ni crees commits. Si es una implementación, trabaja en una rama apropiada, limita el alcance, documenta los cambios y valida el resultado.

## 12. Registro de actualizaciones

Añadir aquí cada hito relevante:
- Fecha.
- Rama y commit.
- Objetivo.
- Archivos modificados.
- Decisiones tomadas y motivo.
- Pruebas ejecutadas y resultado.
- Limitaciones pendientes.

No sobrescribir decisiones anteriores sin registrar qué cambió y por qué.

---

**Regla de continuidad:** si se pierde el historial de ChatGPT, comenzar por este documento y por el estado actual del repositorio. El código y los registros de GitHub son la fuente de verdad técnica; este documento es el mapa de contexto y debe actualizarse a medida que el proyecto evoluciona.
