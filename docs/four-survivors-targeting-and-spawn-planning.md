# Cooperative target selection and supplemental spawn planning

## AI target selection

`target_select.*` is a pure, backend-neutral policy module for an actor that needs to choose among P1-P4. The caller supplies a snapshot of each player's logical identity, world position and eligibility flags.

Eligibility requires all three: active, alive and targetable. Selection uses Manhattan distance (|dx| + |dy|), matching the native actor_nearest routine, stable P1-to-P4 tie-breaking and an optional distance switching margin. If the current target remains eligible, the selector retains it until a challenger is closer by more than the configured margin. Arithmetic saturates at `UINT64_MAX` for extreme coordinates.

The module does not read actor state, choose a game-specific target priority, mutate AI, or infer eligibility from legacy A/B collision IDs. A future AI adapter must construct the candidate snapshot from the native Player Manager and Player Runtime.

## Supplemental P3/P4 spawn planning

`spawn_plan.*` selects two distinct candidates for supplemental players while preserving all existing player positions. A candidate must pass three independent gates: `map_valid` (terrain), `actors_clear` (active collidable actor clearance), and `hazard_free` (caller-owned scripted/non-colliding hazard checks).

Among eligible pairs, the planner maximizes the minimum squared distance to every occupied player and between the two new players. It enforces the caller-supplied minimum separation and resolves equal scores by candidate order. It does not invent coordinates, parse ROM level records, or decide what constitutes safe terrain.

This design intentionally leaves original P1/P2 start positions untouched. The actual per-level candidate generator and separation thresholds remain unimplemented until the 56 level maps and collision semantics can be inspected with the user's local reference ROM.

## Terrain-backed candidate validation

`spawn_terrain.*` now calls the port's native `terrain_out_of_bounds()` and `terrain_blocked()` routines. It validates the player's actual 3x2 tile footprint against the expanded level tilemap and the solid-terrain attribute bit. It marks `map_valid` only when the point is in bounds and the six-tile footprint is not blocked. It deliberately does not set `hazard_free`: dynamic actor overlap, active hazards, scripted triggers and other occupancy rules must be checked independently before a candidate can be passed to the pair planner.

The level collision path reads the expanded tilemap in WRAM bank `$7F` and the level's 512-word tile-attribute table; the source block map alone is not sufficient. The player footprint has six probes (three tiles across, two rows), and the separate enemy-solid bit is not a substitute for the player's bit-0 check.

## Dynamic actor and hazard clearance

`spawn_clearance.*` adds a fail-closed geometric policy adapter for dynamic blockers. The caller supplies each active actor/hazard's world position, conservative radius, and an explicit `blocks_spawn` classification. The dynamic-clearance result is stored separately in `actors_clear` only when every relevant blocker lies strictly outside the combined candidate/obstacle radii; touching the boundary is blocked. The caller-owned `hazard_free` flag is not overwritten. Inactive and explicitly nonblocking actors are ignored. The adapter never interprets collision IDs or decides which actor classes are dangerous, because those classifications still require source/runtime tracing. It preserves `map_valid` independently and clears `actors_clear` before validation so invalid input cannot leave a stale actor-clearance approval.

The adapter is not yet connected to the WRAM actor list. A future runtime collector must enumerate live actors, normalize world coordinates and classify blocking hazards from verified collision semantics before passing this snapshot to the clearance policy. Until then, it is a tested policy component, not proof that a live level has been cleared of enemies or scripted hazards.

## Combined candidate validation

`spawn_candidate_validation.*` composes the native terrain validator, all-slot actor snapshot and dynamic clearance policy. It takes candidate coordinates and radii, snapshots the 32 actor slots once, then sets `map_valid` and `actors_clear` independently for each candidate. It preserves `hazard_free` so a separate scripted-hazard/trigger pass must explicitly approve that third gate. The planner now rejects a candidate unless all three flags are true. Five synthetic-WRAM tests cover the combined pipeline, terrain rejection, legacy-player exclusion, preservation of the scripted-hazard gate and fail-closed inputs.

## Runtime actor-slot obstacle snapshot

`spawn_actor_snapshot.*` now enumerates all 32 OAM actor slots directly rather than relying on `W_VISIBLE_ACTORS`, which contains only camera-culled records. It includes every active, world-space record with a nonzero collision ID as a conservative blocker, and excludes inactive slots, screen-space records, legacy P1/P2 records and all player/weapon records retained by `PlayerRuntimeRegistry`. This avoids accidentally treating Four Survivors players as obstacles and does not assume that an unknown nonzero collision ID is harmless.

The snapshot deliberately uses a caller-supplied conservative radius. It may reject positions near pickups, neighbours or other collidable actors that are not actual spawn hazards; this is a safe false positive. It does not identify non-colliding scripted hazards/triggers, and it is not yet called by the game frame. Five synthetic-WRAM tests cover all-slot enumeration (including actors absent from the visible list), filtering, player/weapon exclusion, conservative unknown-ID handling and invalid arguments.

## Test coverage

Target selection: eight ROM-free tests cover nearest eligible target, dead/inactive/untargetable exclusion, deterministic ties, hysteresis retention, threshold switching, invalidated current target, empty/null input and extreme-coordinate saturation.

Spawn planning: nine ROM-free tests cover preservation of existing positions, prevalidated candidate filtering, minimum pair separation, maximin clearance, deterministic tie-breaking, no-safe-pair failure, unoccupied slots, zero-threshold overlap rejection and invalid arguments. Actor-slot obstacle snapshot: five synthetic-WRAM tests cover full-slot enumeration, filtering, player/weapon exclusion and conservative unknown-ID handling. Combined candidate validation: five synthetic-WRAM tests cover the terrain/actor gates and preservation of the external scripted-hazard gate. Dynamic spawn clearance: eight ROM-free tests cover active/blocking filtering, combined-radius overlap, boundary contact, distant blockers, negative coordinates, overflow-safe arithmetic, fail-closed candidate updates and invalid arguments. Terrain validation: six synthetic-WRAM tests cover open terrain, a solid tile, map edges, coordinate range, the dynamic-hazard boundary and invalid arguments.

## Integration boundary

Both modules are policy components only. Neither is wired into the port's emulated AI or player bootstrap. They deliberately require the future runtime adapter to supply verified positions, lifecycle state and map-safe candidates. Their existence does not demonstrate P3/P4 movement, AI targeting or live spawn behavior.
