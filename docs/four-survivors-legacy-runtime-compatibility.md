# Legacy runtime compatibility boundary

## Purpose

`src/four_survivors/legacy_adapter.c` centralizes the audited mapping between stable logical player IDs and the original game's two-player data interface. It is metadata only: resolving a mapping does not access WRAM, create a thread, mutate a movie, or change controller input.

## Confirmed P1/P2 mapping

The adapter exposes the following per-player legacy offsets:

- Health: `0x1cb8 + doubled_player_index`.
- Selected weapon: `0x1cbc + doubled_player_index`.
- Selected item: `0x1cc0 + doubled_player_index`.
- Weapon inventory: `0x1ccc + inventory_stride`.
- Item inventory: `0x1d0c + inventory_stride`.
- Lives: `0x1d4c + doubled_player_index`.
- Score: `0x1e72 + logical_player_index * 4`.
- Rescued-neighbor count: `0x1f9c + doubled_player_index`.
- HUD panel: `0x1e88 + doubled_player_index`.

P1 uses logical index 0, doubled index 0, inventory stride 0, level-record stride 0 and movie port 0. P2 uses logical index 1, doubled index 2, inventory stride `0x20`, level-record stride 4 and movie port 1. The offsets and strides correspond to the inspected port source and WRAM audit.

## Explicit P3/P4 boundary

P3 and P4 return `LEGACY_ADAPTER_ERROR_UNSUPPORTED_PLAYER`. The adapter does not extrapolate legacy addresses for them. Their health, inventory, lives, score and rescue state must remain in Four Survivors native storage until a separately validated runtime bridge exists.

## Movie/replay compatibility

The original movie path remains two-port:

- `MOVIE_PORTS` remains 2.
- Existing `Movie.track` and `MovieInput.port` semantics are unchanged.
- The adapter reports the legacy port for P1/P2 only; it does not serialize P3/P4 or alter old movie files.
- P3/P4 input must be delivered through a future native input-to-player runtime path, not through SNES ports 2 or 3.

## Actor pages, tasks and display records are not player IDs

A logical `PlayerId` is not a scheduler slot, direct-page address, actor record pointer, OAM index or collision ID.

The existing level-start path calls `thread_spawn_low`, which allocates a scheduler slot and creates a thread with a direct page from the ROM's thread tables. A player actor's direct page contains `PLAYER_DP_INDEX`; collision handlers interpret `ACTOR_DP_PLAYER` as an already doubled P1/P2 index. Display records and thread slots are allocated through separate runtime paths.

Therefore, future integration must retain explicit runtime handles for each active player (thread slot/direct page and actor display record) rather than deriving them from P1–P4 enum values. The current adapter intentionally does not invent those handles or claim that P3/P4 actor creation is solved.

## Integration sequence and safety gates

1. Keep the legacy adapter as a read-only mapping contract and test P1/P2 offsets exactly.
2. Keep P3/P4 state in native stores; add a runtime-owned binding object only after the actor/thread creation path is traced end-to-end.
3. Adapt the existing P1/P2 input path without changing movie parsing, replay, `MOVIE_PORTS`, or SNES input writes.
4. Add P3/P4 native input delivery only after the engine can address their own thread pages and actor records.
5. Add compatibility assertions and ROM/movie differential tests for original one-/two-player runs before enabling the new path.
6. Validate actor targeting, collision dispatch, HUD, score, inventory and rescue behavior before any four-player gameplay claim.

## Tests and limits

The standalone adapter tests verify the exact P1/P2 offsets, both legacy movie port indices, and explicit rejection of P3/P4 without modifying the caller's output structure. They do not exercise WRAM writes, movie parsing, actor creation, SDL input, or runtime gameplay.
