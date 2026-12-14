# Four-player native foundation

## Scope

This change introduces a small, ROM-independent player registry in
`src/four_survivors/`. It is built and tested independently from the original
SNES-compatible game logic.

It does **not** yet create game actors, allocate scheduler threads, accept SDL
controllers, alter WRAM, change the two-port movie format, render a four-player
HUD, or change camera behavior. Those are separate integration steps.

## Player identity and lifecycle

Four stable identities are defined: P1, P2, P3 and P4. Each slot has one of
three states:

`UNREGISTERED -> READY -> ACTIVE -> READY -> UNREGISTERED`

- Registration establishes identity only.
- Activation requires a runtime adapter to supply a page reference, actor
  record reference and scheduler-thread slot.
- Deactivation clears those references but leaves the identity registered.
- Unregistration is rejected while active. The adapter must tear down runtime
  resources before the slot can be removed.
- A generation counter advances on registration, allowing future adapters to
  detect stale references after a slot is reused.

The manager uses fixed storage for four slots, has no dynamic allocation and
depends only on the C standard library. It is not internally synchronized;
calls must be serialized by the game thread or protected by the caller.

## Compatibility boundary

The module is deliberately not linked into `zamn_port` or the playable SDL
frontend yet. This prevents an unreviewed registry from affecting the
co-simulation path, which depends on byte-for-byte SNES WRAM behavior.

The intended integration sequence is:

1. Keep the original P1/P2 startup and page creation unchanged.
2. Introduce the native manager beside the legacy path and verify identity
   mapping without changing game behavior.
3. Add native page/actor creation for P3/P4 with capacity checks.
4. Adapt input, state, HUD, camera, collision and cooperative targeting one
   subsystem at a time.
5. Enable four-player mode only after ROM-backed and runtime validation.

## Explicit non-goals

- No increase to `MOVIE_PORTS` or changes to legacy movie files.
- No writes to hypothetical P3/P4 WRAM addresses.
- No change to the SNES two-player save-state layout.
- No assumption that the scheduler can sustain four players plus the original
  actor load; runtime profiling remains required.
- No invented per-level spawn coordinates.


## Player State Store v0.1

The branch also contains `src/four_survivors/player_state.h` and
`player_state.c`, a separate fixed-capacity store for score and lives for
P1–P4. Initial values are caller-defined; the module does not decide starting
lives, score thresholds, extra-life awards or a game-specific life cap.

Mutations reject invalid IDs, uninitialized slots and arithmetic overflow.
Losing a life at zero is rejected. The store has its own 15-case ROM-free test
executable, compiled with `-Wall -Wextra -Wpedantic -Werror` on GCC/Clang.

The store is not yet connected to the game's score, death, continue or rescue
events. In particular, the legacy score/extra-life rules must be mapped before
it becomes authoritative during gameplay.


## Build finding during CI

The first full headless CI attempt configured successfully and compiled the new
Player Manager target, but stopped in the pre-existing
`src/sound/driver.c::sound_use_driver()`: the file used `NULL` without
including `<stddef.h>`. This was unrelated to Four Survivors. The independent
port branch now adds the missing standard header so the complete headless build
can proceed. The corrected CI run completed successfully: all headless targets built and
both Four Survivors test executables plus the existing ROM-free checks passed.
See [GitHub Actions run 49209722415](https://github.com/BreyDominik/zombies-ate-my-neighbors-pc-port/actions/runs/49209722415).


## Verified CI result

The corrected head completed the Linux headless workflow successfully:
- CMake configuration without SDL: passed.
- Full headless build: passed (219 build steps).
- Player Manager suite: passed.
- Player State Store suite: 15/15 passed.
- Existing ROM-free checks: passed.

This verifies the isolated native modules and the headless baseline. It does
not verify gameplay integration, SDL controller behavior, ROM co-simulation,
level spawns or four-player performance.
