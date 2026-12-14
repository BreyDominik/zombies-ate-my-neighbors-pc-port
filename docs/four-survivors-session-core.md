# Four Survivors session core

## Purpose

`FourSurvivorsSession` composes the isolated native modules into one deterministic session-level owner:

- Player Manager: registration and READY/ACTIVE lifecycle.
- Player State Store: individual score and lives.
- Player Gameplay State Store: health, selections, inventories and rescue counts.
- Input Manager/Input Frame: per-player bindings and normalized per-frame samples.
- Selection Cycle Queue: independent pending weapon/item cycle requests for P1–P4.

## Lifecycle contract

1. `four_survivors_session_init` initializes all four underlying stores.
2. `register_player` registers a logical identity and initializes its score/lives and gameplay state using caller-supplied values. It rolls back the player registration if either state initialization fails.
3. `activate_player` transitions a registered player to ACTIVE.
4. Input samples can only be published for ACTIVE players. A registered-but-READY player cannot publish input.
5. `begin_frame` clears the previous frame's input samples and ages pending selection-cycle requests before the backend publishes new normalized samples.
6. `deactivate_player` clears that player's current input sample and pending selection-cycle requests, then returns it to READY. Its persistent state and device bindings are preserved for later reactivation.
7. `unregister_player` deactivates if necessary, clears the player's sample and pending selection requests, unassigns any gamepad, disables keyboard input, clears both state stores and unregisters the identity.

All calls are synchronous. The owner must serialize access; this module introduces no threads or locks.

## Deliberate boundaries

- The session core does not enumerate SDL devices, poll keyboard/gamepad events, map physical controls, or choose merge/dead-zone policies.
- It does not allocate scheduler threads, direct pages, actor display records, OAM slots, or collision IDs.
- It does not read/write WRAM, alter `MOVIE_PORTS`, alter movie/replay files, or write SNES controller state.
- It does not assign gameplay defaults or caps. The caller provides initial score, lives and health.
- The selection-cycle queue preserves the legacy three-step saturation and 12-frame expiry, but is not yet wired to player-thread execution or actual inventory selection.
- It does not decide how an active player joins/leaves a level or how an actor is spawned.

## Tests

The six tests cover coordinated initialization, active-state input gating, teardown of input bindings/state/selection requests, per-frame selection expiry, four-player independence, and invalid arguments. The headless CI builds the module with warnings as errors and runs the suite without ROM or SDL.

## Integration status

This is a composition layer for the isolated modules, not a live game runtime. A separate engine adapter must create and retain real thread/direct-page/actor-record handles before any P3/P4 player can participate in the original game world.
