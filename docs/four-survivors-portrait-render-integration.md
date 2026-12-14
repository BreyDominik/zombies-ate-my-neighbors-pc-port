# Four Survivors portrait render integration

## Purpose

`four_survivors_portrait_render_apply()` connects the lobby-derived `FourSurvivorsPortraitPlan` to the additive frontend helpers. It allocates four original portrait-frame actors at caller-supplied positions, then copies up to two selected original portrait images into the existing 0x400-byte text-map transfer window. Unjoined or joined-but-unselected slots keep their frame placeholder but do not copy an image.

## Lifecycle

- Require an empty output-handle array so existing actor ownership cannot be overwritten.
- Validate joined/ready/visibility consistency, all even tilemap offsets, visible portrait IDs, the 0x400-byte DMA capacity, destination bounds and pairwise row-span overlap before allocating any actor records.
- Allocate all four frame records transactionally through `portrait_sprites_begin_four()`.
- Copy visible portraits using `portrait_copy_at()`, reusing the original ROM pointer table and image bytes.
- Return the four actor handles to the caller. The caller retains them for the lifetime of the lobby presentation and releases them through `portrait_sprites_end_four()`.

If an unexpected copy failure occurs after frame allocation, the helper attempts frame teardown. If teardown fails, the handles remain in the output array for retry. Tilemap writes already completed are not rolled back; current prevalidation makes the normal copy path deterministic for valid plans.

## Boundaries

The helper validates that visible portrait row spans do not overlap and that destinations remain inside the existing 0x400-byte portrait DMA window, but it does not choose their layout. The caller must still supply suitable non-overlapping tilemap offsets and four screen positions based on ROM-backed UI inspection. It does not draw names, join prompts, cursors or ready indicators; those can consume the same plan's joined/ready fields separately. It does not create in-level player actors or change the original two-player menu.

## Tests

Eight synthetic tests verify a three-player lobby using the two original portrait images, preservation of the unjoined fourth slot, invalid-plan rejection before allocation, third-visible-portrait rejection, overlapping-destination rejection, out-of-range destination rejection, inconsistent joined/ready/visibility rejection, nonempty-handle protection and null-input handling.


## Legacy portrait-map capacity

The original portrait text-map DMA job at `$80:9A90` transfers exactly `0x0400` bytes from WRAM `$7E:6502` to VRAM `$71A0`. Each portrait occupies 13 tiles by 16 rows, with 26 bytes written per row and a 64-byte row stride; the final written byte is at offset `0x03D9`. The existing map can therefore hold at most two non-overlapping portrait images side by side (for example offsets `0x0000` and `0x001A`).

The renderer now rejects any visible portrait whose footprint exceeds the 0x400-byte transfer window, and rejects overlapping row spans before allocating frame actors. Four frame placeholders can be allocated, but three or four simultaneously visible portrait images are not supported by the legacy DMA path. A future four-portrait lobby must provide a separately audited map buffer, VRAM region and DMA transfer; this implementation deliberately does not enlarge the original transfer or write into adjacent WRAM/VRAM based on assumptions.
