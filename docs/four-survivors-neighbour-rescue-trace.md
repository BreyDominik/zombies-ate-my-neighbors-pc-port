# Ordinary neighbour rescue: native/ROM boundary trace

## Finding

The native port does not currently implement the ordinary saved-neighbour routine at `$83:A1D5`. The native neighbour-thread code prepares the call and deliberately leaves execution at the ROM entry point. Consequently, the ordinary rescue counter write is still on the emulated-ROM side of the boundary; it is not a native C write that can be extended by adding another array index.

## Trace

1. A victim's collision handler is `victim_collide` at `$83:A364` (`src/port/collide.c`). For claim IDs A/B it stores a claimant marker in the victim's direct page, latches `VICTIM_EVENT_CLAIMED`, disables the victim's collision ID and parks the victim thread. It does not write `W_RESCUED`.
2. The victim thread later sets its told/event state. The neighbour thread reads that state in `neighbour_told` (`src/port/neighbour_thread.c`).
3. For an ordinary saved outcome, `neighbour_told` calls `save()`. That helper only sets the saved picture in A, the award in X, and advances `c->pc` to the ROM call site corresponding to `$83:A1D5`. It does not increment a rescue counter in native C.
4. The header `src/port/neighbour_thread.h` documents `$83:A1D5` as the saved-neighbour path: it counts the neighbour for the player, records the neighbour kind in that player's saved list, awards points, and starts the rise animation.
5. The port's level-end code separately names `W_SAVED = 0x1f9c` and `W_SAVED_B = 0x1f9e`. Its 40,000-point bonus path increments `W_SAVED + W_AT` under a combined-total ceiling. This is a distinct bonus path and must not be mistaken for the ordinary rescue writer.
6. `player_frame.c::level_goes_on()` reads the OR of the two legacy words at `0x1f9c` and `0x1f9e` to decide whether a completed rescue set permits level progression.

## Two-player assumptions on the saved path

The native neighbour-thread code has a further explicit two-side boundary in `neighbour_thread_needs_met()`:

- It derives the side as either `0x0000` or `0x0002) from the emulated CPU's N flag.
- It searches only `W_SCORE_SLOT_SIDE` and `W_SCORE_SLOT_SIDE + 2`.
- It accepts only the two known saved-list jump-table targets, `SAVED_SLOT_A_PC` or `SAVED_SLOT_B_PC`.

The score module's `score_slot()` likewise recognizes only side values 0 and 2. This confirms that ordinary saved-neighbour attribution, saved-kind lists and score-slot routing are still two-player ROM-compatible paths. P3/P4 cannot be introduced by changing only the two rescue-counter words.

## Four Survivors requirements

A correct native four-player rescue implementation will need a logical `PlayerId` captured at claim time and carried through the victim's latched event into the saved-neighbour completion path. It must then update, atomically and exactly once:

- the correct player's native rescue count;
- the correct player's saved-neighbour-kind list (including its capacity and display/tally semantics);
- the correct player's score and award threshold path;
- the global remaining-neighbour count and level-completion condition.

The existing A/B claimant markers are not a safe representation for P3/P4. The native runtime must retain the claimant's logical identity independently of legacy collision IDs and score-side flags.

## What remains unproven

This static source trace identifies the native-to-ROM call boundary and the two-side assumptions, but it does not identify the exact instruction in the ROM routine that increments `0x1f9c/0x1f9e`, nor all writes to the saved-kind lists. Those must be traced against the user's local reference ROM or through the port's ROM-aware execution/differential harness. No P3/P4 WRAM addresses or saved-list offsets should be inferred before that trace.

## Validation status

Documentation-only audit. No gameplay code, WRAM layout, ROM, assets, movie format or upstream repository was changed.
