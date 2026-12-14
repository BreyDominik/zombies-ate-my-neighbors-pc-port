# Four Survivors character-selection core

## Purpose

This module stores one selected portrait-character ID per logical PlayerId (P1–P4). The logical PlayerId remains unique even when two players choose the same portrait ID. This is a native, ROM-independent state primitive for a future Four Survivors lobby; it does not alter the original two-player menu, portrait routines or WRAM layout.

## Catalog contract

The caller may supply a validated catalog or use `character_selection_init_original_roster()`, which exposes the two IDs accepted by the original portrait-copy routine: 0 and 2. In `portrait_copy()`, the character ID is doubled before lookup, and `portrait_copy_supported()` accepts only X values 0 or 4 and screen sides 0 or 2. This establishes a two-entry portrait contract, not the complete playable-character or gameplay-sprite roster. The original portrait renderer also accepts only two screen-side destinations and allocates two portrait actor records; P3/P4 need a separate four-position rendering path. The helper requires the caller to choose whether duplicate portrait selections are allowed.

The catalog storage is borrowed, immutable for the lifetime of the selection object, and must outlive it. Initialization rejects a missing/empty catalog and duplicate IDs in the catalog.

Duplicate portrait selections are controlled by an explicit catalog policy. This avoids assuming whether the four-player mode should allow multiple players to display the same original character. This policy affects only the selected portrait ID: it must not be used as a substitute for unique PlayerId, collision ownership, score ownership or runtime handles. Those remain separate four-player identities.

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
- No four-position portrait rendering, sprite/metasprite loading or in-level character animation.
- No mapping from portrait ID to unique gameplay side/score ownership; logical PlayerId and runtime ownership remain separate.
- The built-in roster contains only the two portrait IDs verified by `portrait_copy_supported()`; it is not evidence that all gameplay character data has been mapped.
- No default duplicate-selection policy; the caller must choose it explicitly.
- Not yet composed into the session or a live lobby. The original two-player menu remains untouched.

## Tests

Nine ROM-free tests cover independent P1–P4 selections, configurable duplicate policy, same-player reselection, rejection of unknown IDs without mutation, per-player clearing, invalid catalogs, invalid arguments, assigning the two original portrait IDs (0 and 2) across four players when duplicates are enabled, and rejection of duplicates when that policy is disabled. The target is included in the headless CI workflow.