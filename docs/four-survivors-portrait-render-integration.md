# Four Survivors portrait render integration

## Purpose

`four_survivors_portrait_render_apply()` connects the lobby-derived `FourSurvivorsPortraitPlan` to the additive frontend helpers. It allocates four original portrait-frame actors at caller-supplied positions, then copies each selected original portrait image to its caller-supplied tilemap destination. Unjoined or joined-but-unselected slots keep their frame placeholder but do not copy an image.

## Lifecycle

- Require an empty output-handle array so existing actor ownership cannot be overwritten.\n- Validate joined/ready/visibility consistency, all even tilemap offsets, visible portrait IDs, destination bounds and pairwise row-span overlap before allocating any actor records.
- Allocate all four frame records transactionally through `portrait_sprites_begin_four()`.
- Copy visible portraits using `portrait_copy_at()`, reusing the original ROM pointer table and image bytes.
- Return the four actor handles to the caller. The caller retains them for the lifetime of the lobby presentation and releases them through `portrait_sprites_end_four()`.

If an unexpected copy failure occurs after frame allocation, the helper attempts frame teardown. If teardown fails, the handles remain in the output array for retry. Tilemap writes already completed are not rolled back; current prevalidation makes the normal copy path deterministic for valid plans.

## Boundaries

The helper validates that visible portrait row spans do not overlap and that destinations remain inside WRAM, but it does not choose their layout. The caller must still supply suitable non-overlapping tilemap offsets and four screen positions based on ROM-backed UI inspection. It does not draw names, join prompts, cursors or ready indicators; those can consume the same plan's joined/ready fields separately. It does not create in-level player actors or change the original two-player menu.

## Tests

Seven synthetic tests verify a three-player lobby using the two original portrait images, preservation of the unjoined fourth slot, invalid-plan rejection before allocation, overlapping-destination rejection, out-of-range destination rejection, inconsistent joined/ready/visibility rejection, nonempty-handle protection and null-input handling.
