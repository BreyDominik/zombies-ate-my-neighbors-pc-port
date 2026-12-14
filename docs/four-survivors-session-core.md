# Four Survivors session core

## Purpose

`FourSurvivorsSession` composes the isolated native modules into one deterministic session-level owner:

- Player Manager: registration and READY/ACTIVE lifecycle.
- Player State Store: individual score and lives.
- Player Gameplay State Store: health, selections, inventories and rescue counts.
- Input Manager/Input Frame: per-player bindings and normalized per-frame samples.
- Input Action Dispatcher: rising-edge detection for semantic weapon/item/use/fire actions.
- Selection Cycle Queue: independent pending weapon/item cycle requests for P1–P4.

## Lifecycle contract

1. `four_survivors_session_init` initializes all four underlying stores.
2. `register_player` registers a logical identity and initializes its score/lives and gameplay state using caller-supplied values. It rolls back the player registration if either state initialization fails.
3. `activate_player` transitions a registered player to ACTIVE.
4. Input samples can only be published for ACTIVE players. A registered-but-READY player cannot publish input.
5. `begin_frame` clears the previous frame's input samples and pressed-action edge mask, then ages pending selection-cycle requests before the backend publishes new normalized samples.
6. `publish_input` dispatches rising edges from the normalized semantic action mask. Weapon/item cycle presses enter that player's independent selection queue; repeated publication of an unchanged held mask does not repeat the action. The session exposes the accumulated per-frame edge mask so a native player-frame consumer can later handle fire/use actions.
7. `deactivate_player` clears that player's current input sample, pending selection-cycle requests and previous action mask, then returns it to READY. Its persistent state and device bindings are preserved for later reactivation.
8. `unregister_player` deactivates if necessary, clears the player's sample and pending selection/action state, unassigns any gamepad, disables keyboard input, clears both state stores and unregisters the identity.

All calls are synchronous. The owner must serialize access; this module introduces no threads or locks.

## Deliberate boundaries

- The session core does not enumerate SDL devices, poll keyboard/gamepad events, map physical controls to semantic actions, or choose merge/dead-zone policies.
- It does not allocate scheduler threads, direct pages, actor display records, OAM slots, or collision IDs.
- It does not read/write WRAM, alter `MOVIE_PORTS`, alter movie/replay files, or write SNES controller state.
- It does not assign gameplay defaults or caps. The caller provides initial score, lives and health.
- Semantic action bits are backend-neutral. The original game uses B for weapon cycling, A for item cycling, X for item use and Y for firing; the native backend must map physical controls to those actions.
- The selection-cycle queue preserves the legacy three-step saturation and 12-frame expiry and is fed by normalized rising edges. `four_survivors_session_apply_selection_cycles` applies at most one pending step per channel to each active player's native inventory, skipping empty slots and wrapping at the inventory boundary. This is native session behavior; it is not yet connected to the live player-thread execution path.
- FIRE and USE_ITEM edges are exposed by the action dispatcher but no combat/item-use behavior is executed yet.
- It does not decide how an active player joins/leaves a level or how an actor is spawned.

## Tests

The nine tests cover coordinated initialization, active-state input gating, teardown of input bindings/state/selection/action requests, per-frame selection expiry, normalized action dispatch and lifecycle reset, gamepad-disconnect cleanup/recovery, queued selection application to independent inventories, four-player independence, and invalid arguments. The headless CI builds the module with warnings as errors and runs the suite without ROM or SDL.

## Integration status

This is a composition layer for the isolated modules, not a live game runtime. A separate engine adapter must create and retain real thread/direct-page/actor-record handles before any P3/P4 player can participate in the original game world.
