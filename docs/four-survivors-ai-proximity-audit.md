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

`martian.c::find_target()` calls `actor_nearest_counted()`. Separately, `a_player_is_above()` iterates a fixed two-element A/B record list. A four-player martian implementation therefore needs both a correct nearest-target source and a four-player replacement for the vertical-player query; changing only `actor_nearest` would be incomplete.

## New policy module alignment

`target_select.*` uses Manhattan distance to match the metric of the native `actor_nearest` search, with stable P1-to-P4 tie-breaking and optional switching hysteresis. The caller must provide the active/alive/targetable snapshot and actual world coordinates.

This module is not wired into the legacy AI. The AI adapter must preserve the original candidate classes, flags, update cadence and target-retention semantics where required. It must not reinterpret collision IDs `0x38` or `0x01` as supplemental players.

## Spawn terrain validation

The native `terrain_out_of_bounds()` and `terrain_blocked()` routines provide the map-side checks for player spawn candidates. The latter tests a 3x2 tile footprint using the player's solid-terrain attribute bit; the expanded tilemap and tile-attribute table are both required. The new `spawn_terrain.*` adapter calls those routines and intentionally leaves dynamic hazard/actor clearance unverified. A candidate must not be marked `hazard_free` until a separate runtime occupancy check succeeds.

The existing `actor_obstacle_at_point()` is not a drop-in validator: it walks the visible-actor list, filters a specific collision-ID set, and explicitly skips the two legacy A/B player records. It cannot prove clearance from P3/P4 or every hazard class.

## Work remaining

- Trace the semantic owners and all uses of collision IDs `0x38` and `0x01`.
- Implement a native PlayerId-based actor enumeration and target query over real runtime bindings.
- Replace hard-coded A/B proximity and tether queries only for Four Survivors sessions; preserve the original one/two-player route.
- Extend Martian and other enemy AI queries that enumerate A/B directly.
- Extend enemy spawn-list distance selection to four active players using the legacy Chebyshev metric and existing cooldown rules.
- Implement dynamic spawn occupancy/hazard checks against actual runtime actor records.
- Validate AI target changes against original ROM traces and representative gameplay.

## Validation status

Static source audit and isolated policy-module tests only. No AI routine, collision ID, enemy spawn behavior, player actor, or original-game path was modified.
