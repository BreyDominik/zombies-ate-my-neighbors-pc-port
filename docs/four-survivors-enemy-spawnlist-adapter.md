# Four Survivors enemy spawnlist adapter

## Purpose

`four_survivors_spawnlist_frame()` is a separate four-player counterpart to the original `spawnlist_frame()`. It preserves the ten-byte ROM place format, one-place-per-frame scan cadence, per-place rest counters, strict `SPAWNLIST_NEAR` threshold and `spawn_has_room()` capacity gate. It replaces only the legacy A/B nearest-player measurement with the four-player runtime snapshot.

## Frame behavior

- Capacity exhaustion holds the frame without advancing the place index.
- A place with a nonzero rest counter decrements once and advances without measuring.
- A ready place reads X/Y from the same ROM list record, measures the original 16-bit modular Chebyshev distance to every `position_valid` P1–P4 player, and updates the nearest place only on a strictly smaller distance. Equal distances retain the earlier place.
- The zero-rest list terminator ends the scan. If the best distance is at least `SPAWNLIST_NEAR`, the pass resets. Otherwise the nearest place's original rest value is written back to `W_SPAWNLIST_REST` and the function returns `SPAWNLIST_STARTS`.

The helper's supported check validates bank and list bounds but deliberately does not require `W_PLAYER_A_RECORD` or `W_PLAYER_B_RECORD`. This allows a Four Survivors-only runtime with P3/P4 positions and no legacy A/B record pointers.

## Deliberate boundaries

- The original `spawnlist_frame()` and `spawnlist_frame_supported()` are unchanged.
- The new helper does not spawn the creature itself; the caller must perform the original place-to-thread spawn handoff when it receives `SPAWNLIST_STARTS`.
- It does not replace the original ROM list, rest timers, spawn capacity or enemy thread lifecycle.
- Runtime candidate eligibility follows `position_valid` (active, alive, active actor, world-space), not merely a nonzero legacy record pointer.
- The helper is not yet called by a live Four Survivors player/enemy thread.

## Tests

Nine synthetic-WRAM/ROM tests cover nearest-of-four measurement, end-of-list start and cooldown write, rest countdown, capacity gate, no-player fail-closed behavior, independence from legacy A/B record pointers, legacy 16-bit distance wrap, parity against the original `nearest_player_dist()` routine for normal/tie/wrap coordinates, and invalid inputs.
