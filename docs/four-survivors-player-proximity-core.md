# Four Survivors player-proximity core

## Purpose

This module generalizes three audited two-player proximity rules without reading WRAM or choosing game-specific thresholds:

- Nearest-player distance uses Chebyshev distance, `max(|dx|, |dy|)`, matching the port's legacy `nearest_player_dist()` used by enemy spawn-list selection.
- Partner proximity uses strict independent axis limits, `|dx| < span` and `|dy| < span`, matching `partner_near()`.
- A tether step is allowed only when it strictly reduces Manhattan distance to a caller-selected anchor, matching the closing-distance comparison in `step_tether_blocked()`; and\n- `player_proximity_any_above()` detects whether any present player has a strictly smaller world Y, generalizing Martian `a_player_is_above()` beyond its fixed A/B record list.

The caller supplies four logical-player candidates, presence state, world coordinates, the excluded mover where applicable, the axis span and the tether anchor. Ties resolve in stable P1-to-P4 order. Distances use widened arithmetic to avoid signed 32-bit overflow.

The runtime-policy adapter maps `PlayerRuntimeSnapshot.position_valid` to candidate presence. That means the adapter includes active, alive, active-actor, world-space players regardless of the draw bit (so blinking players remain present). This is an explicit Four Survivors eligibility policy; it matches the legacy distance metric, but not necessarily the legacy helper's raw nonzero-record eligibility in every transition state.

## Deliberate boundaries

- The module does not choose which teammate anchors a player's tether. The legacy A/B pairing does not establish a safe P3/P4 pairing policy.
- It does not invent the legacy proximity span or movement thresholds; callers must provide values verified for the relevant mode.
- It does not read scheduler slots, collision IDs, actor records or WRAM.
- It does not replace enemy AI, spawn-list or movement code yet. It is a tested policy primitive for a later runtime adapter.

## Tests

Nine ROM-free tests cover Chebyshev metric selection, absent/excluded players, stable ties, strict axis boundaries, nearest in-range partner selection, strict vertical comparison, strict tether closure, extreme-coordinate arithmetic and fail-closed invalid inputs. Runtime-policy adapter tests additionally verify that position-valid but undrawn players remain eligible and that the axis-span query excludes the mover.
