# Cooperative target selection and supplemental spawn planning

## AI target selection

`target_select.*` is a pure, backend-neutral policy module for an actor that needs to choose among P1-P4. The caller supplies a snapshot of each player's logical identity, world position and eligibility flags.

Eligibility requires all three: active, alive and targetable. Selection uses Manhattan distance (|dx| + |dy|), matching the native actor_nearest routine, stable P1-to-P4 tie-breaking and an optional distance switching margin. If the current target remains eligible, the selector retains it until a challenger is closer by more than the configured margin. Arithmetic saturates at `UINT64_MAX` for extreme coordinates.

The module does not read actor state, choose a game-specific target priority, mutate AI, or infer eligibility from legacy A/B collision IDs. A future AI adapter must construct the candidate snapshot from the native Player Manager and Player Runtime.

## Supplemental P3/P4 spawn planning

`spawn_plan.*` selects two distinct candidates for supplemental players while preserving all existing player positions. The map adapter supplies candidates and must mark each one `map_valid` and `hazard_free` only after checking the real level's collision/terrain and hazard state.

Among eligible pairs, the planner maximizes the minimum squared distance to every occupied player and between the two new players. It enforces the caller-supplied minimum separation and resolves equal scores by candidate order. It does not invent coordinates, parse ROM level records, or decide what constitutes safe terrain.

This design intentionally leaves original P1/P2 start positions untouched. The actual per-level candidate generator and separation thresholds remain unimplemented until the 56 level maps and collision semantics can be inspected with the user's local reference ROM.

## Terrain-backed candidate validation

`spawn_terrain.*` now calls the port's native `terrain_out_of_bounds()` and `terrain_blocked()` routines. It validates the player's actual 3x2 tile footprint against the expanded level tilemap and the solid-terrain attribute bit. It marks `map_valid` only when the point is in bounds and the six-tile footprint is not blocked. It deliberately does not set `hazard_free`: dynamic actor overlap, active hazards, scripted triggers and other occupancy rules must be checked independently before a candidate can be passed to the pair planner.

The level collision path reads the expanded tilemap in WRAM bank `$7F` and the level's 512-word tile-attribute table; the source block map alone is not sufficient. The player footprint has six probes (three tiles across, two rows), and the separate enemy-solid bit is not a substitute for the player's bit-0 check.

## Test coverage

Target selection: eight ROM-free tests cover nearest eligible target, dead/inactive/untargetable exclusion, deterministic ties, hysteresis retention, threshold switching, invalidated current target, empty/null input and extreme-coordinate saturation.

Spawn planning: nine ROM-free tests cover preservation of existing positions, prevalidated candidate filtering, minimum pair separation, maximin clearance, deterministic tie-breaking, no-safe-pair failure, unoccupied slots, zero-threshold overlap rejection and invalid arguments. Terrain validation: six synthetic-WRAM tests cover open terrain, a solid tile, map edges, coordinate range, the dynamic-hazard boundary and invalid arguments.

## Integration boundary

Both modules are policy components only. Neither is wired into the port's emulated AI or player bootstrap. They deliberately require the future runtime adapter to supply verified positions, lifecycle state and map-safe candidates. Their existence does not demonstrate P3/P4 movement, AI targeting or live spawn behavior.
