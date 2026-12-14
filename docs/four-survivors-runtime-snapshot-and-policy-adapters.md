# Four-player runtime snapshot and policy adapters

## Runtime snapshot

`runtime_snapshot.*` is the read-only bridge between logical session state, the runtime-handle registry and the port's WRAM actor records.

For each registered PlayerId it:

1. Reads lifecycle state from `FourSurvivorsSession`.
2. Reads current health from the native gameplay state store.
3. Resolves the player display-record offset only through `PlayerRuntimeRegistry`; the registry also retains the separate hand-weapon record for ownership and teardown.
4. Retains both the player and weapon record handles in the snapshot, and reads `ACTOR_X`, `ACTOR_Y` and `ACTOR_FLAGS` from the player record.
5. Marks a world position valid only when the player is active, has nonzero health, the actor has `ACTOR_ACTIVE`, and it is not a screen-space record.
6. Marks a player targetable only when the world position is valid and `ACTOR_DRAW` is set.

Camera eligibility deliberately does not require the draw bit, so a temporarily invisible/blinking player can remain part of the shared camera group. AI targetability mirrors the native `actor_nearest` draw/active gates while avoiding legacy collision-ID assumptions: the runtime registry already establishes that the record belongs to a logical PlayerId.

The snapshot is read-only. It does not allocate actors, mutate WRAM, create threads or infer actor-record addresses from player IDs.

## Policy adapters

`runtime_policy_adapters.*` converts one runtime snapshot into the pure AI and camera policies:

- `player_target_select_from_runtime()` passes active/alive/targetable state and actual world coordinates into the Manhattan target selector.
- `player_proximity_any_above_from_runtime()` generalizes the Martian's strict vertical player check across all present runtime players.
- `enemy_spawn_select_from_runtime()` evaluates ready enemy spawn places against all position-valid players using the legacy Chebyshev metric and a caller-supplied strict near threshold.
- `camera_group_bounds_from_runtime()` passes camera-eligible positions into the four-player bounding-box helper.
- `camera_group_fit_metric_from_runtime()` computes the padded viewport fit ratio from the same runtime positions, failing closed for empty groups or invalid viewport/padding values.
- `camera_manager_update_from_runtime()` feeds camera-eligible actor positions into the integrated group-bounds/fit-metric/Shared-Split controller for one coherent frame.
- `player_spawn_plan_from_runtime()` converts a caller-selected mask of already-positioned players into fixed occupants, then plans P3/P4 candidates without moving them.

This closes the data path from actual actor records to policy decisions without changing the legacy AI or camera loop. The game still needs a runtime coordinator to call these adapters at the correct points in each frame.

## Test coverage

Runtime snapshot: six synthetic-WRAM tests cover actual handle resolution including all four players and eight distinct actor records, unregistered/READY/unbound players, zero health, actor flags, screen-space exclusion and invalid arguments.

Runtime policy adapters: fourteen synthetic-WRAM tests cover AI target selection, camera bounds, dead/undrawn eligibility, supplemental spawn planning, null snapshots, Martian vertical checks, enemy spawn-place selection, nearest-player proximity, partner-axis proximity, runtime camera fit, full Shared/Split transitions from live actor snapshots and no-player state preservation.

## Remaining runtime work

- Implement the native player thread entry and player-specific actor-record initialization.
- Make scheduler, direct-page and actor-record allocation transactional, with rollback on partial failure.
- Call the snapshot builder only after all actual handles are bound.
- Integrate AI and camera adapters into the native game frame at verified lifecycle points.
- Preserve the original P1/P2 ROM path and compare original sessions against the movie/cosimulation corpus.
- Validate with the user's local ROM and real gameplay before treating any four-player runtime behavior as complete.

## Validation status

The modules compile with warnings as errors and run under headless CI using synthetic WRAM. This validates the bridge's data contracts, not actual four-player actor creation or gameplay.
