# Four Survivors portrait-rendering primitives

## Purpose

The original menu portrait path supports two portrait image IDs (0 and 2), two fixed screen destinations and a 0x400-byte text-map DMA window. The original functions remain unchanged. Two additive primitives now let a future native four-player lobby reuse the original art and frame sprite while supplying its own layout.

## Tilemap portrait copy

`portrait_copy_at()` reads the same `PORTRAIT_PICTURES` far-pointer table as the original routine, accepts only the verified portrait X offsets 0 or 4, and copies the 16-row by 0x1A-byte image to `PORTRAIT_MAP_AT + destination_offset`. The destination offset must be even, must keep the full 16-row copy within the original 0x400-byte portrait-map DMA window, and is supplied by the caller. This bypasses the original `PORTRAIT_PLACES` table, which contains only the two legacy screen positions.

The low-level copy helper does not reserve tilemap regions or check overlap. The higher-level `portrait_render_apply()` validates the visible destinations against the legacy 0x400-byte DMA window and rejects overlapping row spans. The caller must still supply offsets and screen positions based on local-ROM UI inspection. The original `portrait_copy()` and `portrait_copy_supported()` are untouched.

## Four portrait frame sprites

`portrait_sprites_begin_four()` allocates four actor display records using the port's existing `actor_slot_alloc()` routine. The caller supplies four screen-space X/Y positions. All four records use the original `PORTRAIT_SPRITE_PICTURE`, bank and flags.

The operation requires the current scheduler task to be a live slot and validates the complete actor list before mutation. It allocates all four records before dressing them. If capacity is exhausted partway through, it frees the partial allocation in reverse order and verifies that the original actor-list head is restored. Rollback failure is reported separately and retains the handles for diagnosis. The paired `portrait_sprites_end_four()` validates the exact current scheduler owner, four distinct actor handles and actor-list integrity before freeing in reverse order. It accepts already-freed records, so a partially completed teardown can be retried. The original two-record `portrait_sprites_begin()` remains unchanged.

## Deliberate boundaries

- These helpers reuse the original portrait image and frame assets; they do not create or redesign characters.
- They do not choose four screen positions or four tilemap offsets.
- They do not implement the lobby's text, cursor, join prompts, ready indicators or input mapping.
- They do not create in-level player actors, gameplay metasprites, collision identities or player threads.
- They do not prove that portrait IDs 0 and 2 map to compatible in-level character animations.
- No ROM asset data is stored in the repository; all image data is read from the user's local original ROM at runtime.

## Tests

Eight synthetic tests cover portrait data copied from a synthetic ROM into a caller-selected map offset, rejection of invalid copy requests without mutation, successful four-frame allocation, rollback when only three actor slots remain, rejection of an invalid thread or corrupt actor list, idempotent teardown, owner mismatch and retry after partial cleanup. These tests validate the new helper contracts, not the actual visual layout in the game.


## Lobby-to-portrait render plan

`portrait_plan.*` bridges the ROM-independent four-player lobby state to the frontend rendering primitives. For each joined player with a selected original character it maps ID 0 to native copy selector 0, and ID 2 to selector 4. Joined-but-unselected slots remain placeholders; unjoined slots retain their frame position but request no portrait copy. The plan also carries each slot's joined/ready state and caller-supplied tilemap offsets and four frame positions without inventing a layout.

The plan builder is read-only and transactional: it validates all offsets and every available joined-player selection into a temporary result, then publishes the plan only after every slot is valid. Missing selections are an expected placeholder state, not an error. The caller can use the resulting plan with `portrait_copy_at()` and `portrait_sprites_begin_four()`. It does not copy ROM data, allocate actor records, or choose screen/tilemap coordinates.

Six ROM-free tests cover original-ID mapping across P1–P4, unjoined slots, joined-but-unselected placeholders, ready-state propagation, odd-offset rejection and invalid/uninitialized inputs.
