# Four Survivors character-selection core

## Purpose

This module stores one opaque character ID per logical PlayerId (P1–P4). It is a native, ROM-independent state primitive for a future Four Survivors lobby. It does not alter the original two-player menu, portrait routines or WRAM layout.

## Catalog contract

The caller may supply a validated catalog or use `character_selection_init_original_roster()`, which provides the two IDs accepted by the original portrait path: 0 and 2. `portrait_copy_supported()` accepts doubled X values 0 and 4. The helper requires the caller to choose whether duplicates are allowed; the four-player mode needs that policy enabled if all four players are to use only the original two characters.

The catalog storage is borrowed, immutable for the lifetime of the selection object, and must outlive it. Initialization rejects a missing/empty catalog and duplicate IDs in the catalog.

Duplicate player selections are controlled by an explicit catalog policy. This avoids assuming whether the four-player mode should allow multiple players to use the same original character. The policy must be chosen by the lobby/integration layer after the character roster is verified.

## Operations

- Initialize from a caller-owned catalog.
- Set a character for any of P1–P4, rejecting IDs not in the catalog.
- Optionally reject a character already selected by another player.
- Replace a player's own selection without treating it as a conflict.
- Clear one player's selection without affecting the others.
- Read a selected ID and count selected players.

Failed updates are atomic: an unknown or conflicting character leaves the previous selection unchanged.

## Deliberate limits

- No ROM table parsing or asset extraction.
- No portrait rendering, sprite/metasprite loading or character animation.
- No hardcoded assumptions about the number of original characters or their IDs.
- No default duplicate-selection policy; the caller must choose it explicitly.
- Not yet composed into the session or a live lobby. The original two-player menu remains untouched.

## Tests

Nine ROM-free tests cover independent P1–P4 selections, configurable duplicate policy, same-player reselection, rejection of unknown IDs without mutation, per-player clearing, invalid catalogs, invalid arguments, assigning the two original portrait IDs (0 and 2) across four players when duplicates are enabled, and rejection of duplicates when that policy is disabled. The target is included in the headless CI workflow.