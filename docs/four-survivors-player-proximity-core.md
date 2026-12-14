# Four Survivors player-proximity core

## Purpose

This module generalizes three audited two-player distance/proximity rules and one vertical-player query without reading WRAM or choosing game-specific thresholds:

- Nearest-player distance uses widened mathematical Chebyshev distance, `max(|dx|, |dy|)`, for general policy calculations. `player_proximity_nearest_chebyshev_u16()` separately preserves the original SNES routine's 16-bit subtraction and two's-complement absolute-value behavior for the live enemy spawn-list adapter.
- `player_proximity_nearest_within_axis_span()` uses widened signed coordinates; `player_proximity_nearest_within_axis_span_u16()` preserves the original 16-bit modular axis gaps and strict `|dx| < span`, `|dy| < span` gate used by `partner_near()`.
- A tether step is allowed only when it strictly reduces Manhattan distance to a caller-selected anchor, matching the closing-distance comparison in `step_tether_blocked()`. The `_u16` variant preserves the legacy 16-bit wrap in both axis differences and the Manhattan sum; and
- `player_proximity_any_above()` detects whether any present player has a strictly smaller world Y, generalizing Martian `a_player_is_above()` beyond its fixed A/B record list.

The caller supplies four logical-player candidates, presence state, world coordinates, the excluded mover where applicable, the axis span and the tether anchor. Ties resolve in stable P1-to-P4 order. Distances use widened arithmetic to avoid signed 32-bit overflow. This is mathematical coordinate distance, not a simulation of the legacy 16-bit subtraction wrap for out-of-map or extreme coordinate differences; ordinary in-level positions remain within the audited map domain.

The runtime-policy adapter maps `PlayerRuntimeSnapshot.position_valid` to candidate presence. That means the adapter includes active, alive, active-actor, world-space players regardless of the draw bit (so blinking players remain present). This is an explicit Four Survivors eligibility policy; it matches the legacy distance metric, but not necessarily the legacy helper's raw nonzero-record eligibility in every transition state.

## Deliberate boundaries

- The module does not choose which teammate anchors a player's tether. The legacy A/B pairing does not establish a safe P3/P4 pairing policy.
- It does not invent the legacy proximity span or movement thresholds; callers must provide values verified for the relevant mode.
- It does not read scheduler slots, collision IDs, actor records or WRAM.
- It does not replace enemy AI, spawn-list or movement code yet. The enemy spawn-place selector and runtime adapters are tested policy components, not a live replacement for the original spawn-list thread.

## Tests

Twelve ROM-free tests cover mathematical and legacy 16-bit Chebyshev metrics, modular axis-span behavior, modular Manhattan tether behavior, absent/excluded players, stable ties, strict boundaries, nearest in-range partner selection, strict vertical comparison, extreme-coordinate arithmetic and fail-closed invalid inputs. Runtime-policy adapter tests additionally verify that position-valid but undrawn players remain eligible and that the axis-span query excludes the mover.
