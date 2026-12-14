# Four-player AI, proximity and spawn-distance audit

## Existing native routines and their player assumptions

### Movement tether: `step_tether_blocked()` at `$80:A8B3`

The routine identifies the moving player by comparing `W_SCHED_CUR_TASK` with `W_PLAYER_A_TASK`. It then chooses exactly one other record: A uses B, and every non-A task uses A. A second part of the routine measures the separation between the A and B records. This is not a generic partner lookup and cannot safely serve P3/P4.

### Partner proximity: `partner_near()` at `$80:AFFB`

The routine reads `W_PLAYER_A_RECORD` and `W_PLAYER_B_RECORD` directly and determines which one is not the supplied mover record. It tests the two axis gaps independently against the legacy span. It has no PlayerId enumeration and no P3/P4 path.

### Nearest-player distance: `nearest_player_dist()` at `$81:8024`

This helper reads only the A and B record pointers. Its metric is Chebyshev distance, `max(|dx|, |dy|)`, not Euclidean or Manhattan distance. `spawnlist.c` uses it to compare a level's candidate enemy spawn positions against the nearer legacy player. A four-player replacement must compare against all eligible players while preserving the intended metric and cooldown policy.

### Actor target search: `actor_nearest()` at `$80:B123`

The native implementation in `oam.c` walks all 32 actor display records from the highest slot down. It filters on draw/active flags and accepts four collision IDs: `0x05`, `0x06`, `0x38`, and `0x01`. It then selects the closest candidate using Manhattan distance, `|dx| + |dy|`, with a strict-nearer comparison.

The four accepted collision IDs are not proof of four player identities. The first two are explicitly the legacy A/B player IDs; the other two have not been established as P3/P4 and must not be repurposed without tracing their other uses.

### Martian AI

`martian.c::find_target()` calls `actor_nearest_counted()`. Separately, `a_player_is_above()` iterates a fixed two-element A/B record list and returns true when either nonzero record has a strictly smaller world Y than the Martian. A four-player implementation therefore needs both a correct nearest-target source and a four-player vertical-player query; changing only `actor_nearest` would be incomplete. The new `player_proximity_any_above_from_runtime()` adapter evaluates all position-valid runtime players with the same strict Y comparison. It deliberately uses active/alive/world-space eligibility for supplemental players rather than the legacy function's nonzero-pointer-only gate; the original routine remains untouched until a verified Four Survivors call site exists.

## New policy module alignment

`target_select.*` uses Manhattan distance to match the metric of the native `actor_nearest` search, with stable P1-to-P4 tie-breaking and optional switching hysteresis. The caller must provide the active/alive/targetable snapshot and actual world coordinates.

This module is not wired into the legacy AI. The AI adapter must preserve the original candidate classes, flags, update cadence and target-retention semantics where required. It must not reinterpret collision IDs `0x38` or `0x01` as supplemental players. The vertical query is available through `player_proximity_any_above_from_runtime()` but has not been connected to Martian AI.

## Four-player proximity policy

Added `player_proximity.*` as a ROM-independent policy primitive for the three distinct distance semantics and one vertical query found above:

- `player_proximity_nearest_chebyshev()` enumerates all present P1–P4 candidates using widened mathematical `max(|dx|, |dy|)` distance. `player_proximity_nearest_chebyshev_u16()` separately reproduces the legacy 16-bit modular subtraction/absolute-value behavior used by the actual spawn-list adapter.
- `player_proximity_nearest_within_axis_span_u16()` preserves the legacy modular `abs_diff` semantics and strict independent-axis gate `|dx| < 0x80`, `|dy| < 0x80`; the signed-coordinate variant remains available for normalized native positions.
- `player_tether_step_closes_u16()` preserves the strict 16-bit modular Manhattan comparison, including 16-bit sum wrap, used by the outside-window tether path. The signed-coordinate variant remains available for normalized native positions. Both require the caller to supply the anchor and do not reproduce the original rectangular fast path.
- `player_proximity_any_above()` generalizes the strict `player_y < world_y` predicate used by Martian `a_player_is_above()` to all present P1–P4 candidates.

Ten ROM-free tests cover mathematical and legacy 16-bit distance metrics, absent/excluded players, deterministic ties, strict span boundaries, nearest in-range partner selection, strict vertical comparison, strict tether closure and extreme-coordinate safety. Runtime-policy adapters now build these candidate sets from the actual four-player runtime snapshot, using `position_valid` (active, alive, active actor, world-space) rather than the draw bit, so blinking players remain present. This eligibility is an explicit Four Survivors policy and is not claimed to reproduce the legacy helper's raw nonzero-record behavior in every transition state. These are isolated policies, not replacements wired into the existing AI or movement routines.

## Enemy spawn-place selection

The audited `spawnlist_frame()` scans the ROM-defined place list, skips entries with nonzero rest timers, measures each ready place against the nearer player using Chebyshev distance, retains the strictly nearest place in input order, and starts it only when the best distance is below `SPAWNLIST_NEAR`. Rest counters, ROM list decoding and scheduler capacity are separate gates.

Added `enemy_spawn_select.*` as an isolated four-player policy: it chooses the ready place nearest to any present P1–P4 candidate, preserves first-place tie order and uses a caller-supplied strict near threshold. `enemy_spawn_select_from_runtime()` adapts the four-player runtime snapshot using `position_valid`. Five policy tests and a runtime-adapter test cover nearest-player choice, resting-place exclusion, strict threshold, stable ties and empty inputs.

This selector is not yet connected to `spawnlist_frame()`. The live integration must preserve the original ROM place decoding, rest timers, per-place cooldown writes, scheduler capacity checks and the original two-player route. The runtime adapter's active/alive eligibility must also be compared against actual spawn-thread lifecycle behavior before use in gameplay.

## Spawn terrain validation

The native `terrain_out_of_bounds()` and `terrain_blocked()` routines provide the map-side checks for player spawn candidates. The latter tests a 3x2 tile footprint using the player's solid-terrain attribute bit; the expanded tilemap and tile-attribute table are both required. The new `spawn_terrain.*` adapter calls those routines and intentionally leaves dynamic hazard/actor clearance unverified. A candidate must not be marked `hazard_free` until a separate runtime occupancy check succeeds.

The existing `actor_obstacle_at_point()` is not a drop-in validator: it walks the visible-actor list, filters a specific collision-ID set, and explicitly skips the two legacy A/B player records. It cannot prove clearance from P3/P4 or every hazard class.

## Work remaining

- Trace the semantic owners and all uses of collision IDs `0x38` and `0x01`.
- Implement a native PlayerId-based actor enumeration and target query over real runtime bindings.
- Replace hard-coded A/B proximity and tether queries only for Four Survivors sessions; preserve the original one/two-player route.
- Route Martian arrival-state vertical checks through the four-player runtime policy for Four Survivors sessions; preserve the original A/B routine for legacy sessions.
- Extend other enemy AI queries that enumerate A/B directly.
- Integrate the tested four-player enemy spawn-place selector into the Four Survivors spawn-list frame while preserving the original rest counters, ROM decoding and capacity gates.
- Implement dynamic spawn occupancy/hazard checks against actual runtime actor records.
- Validate AI target changes against original ROM traces and representative gameplay.

## Validation status

Static source audit and isolated policy-module tests only. No AI routine, collision ID, enemy spawn behavior, player actor, or original-game path was modified.
