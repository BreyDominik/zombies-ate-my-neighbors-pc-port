# Four Survivors portrait render plan

## Purpose

`four_survivors_portrait_plan_build()` converts the current ROM-independent lobby state and caller-owned layout data into a stable four-slot render plan. It does not draw, allocate actors or access ROM/WRAM.

## Output per logical player

- `joined`: whether the logical player has joined the lobby.
- `ready`: the lobby's current readiness state.
- `portrait_visible`: true only when the player is joined and has a valid selected portrait.
- `portrait_x`: the doubled source-table X offset for the original portrait copy routine: ID 0 maps to 0, ID 2 maps to 4.
- `tilemap_offset`: the caller-supplied even destination offset.
- `frame_position`: the caller-supplied screen-space frame position.

A joined player without a selected portrait remains in the plan with `joined = true`, `ready = false` as applicable, and `portrait_visible = false`, allowing the lobby to display a placeholder. Unjoined slots also keep their frame positions but have no portrait to copy. Unsupported portrait IDs and odd tilemap offsets are rejected.

## Identity and layout boundaries

The plan is indexed by logical PlayerId P1–P4. It does not use portrait IDs as player, score or collision identities. The caller supplies four destination offsets and four frame positions; the plan checks even alignment but does not check final 16-bit copy bounds or overlap. The rendering layer performs copy-bound validation and rejects overlapping visible portraits. Its current verified copy window accommodates at most two visible images; a four-image layout needs a separately validated larger tilemap/VRAM region. The rendering layer can consume the plan with the additive `portrait_copy_at()` and `portrait_sprites_begin_four()` frontend helpers.

## Tests

Six ROM-free tests cover original portrait ID mapping across four logical players, unjoined slots, missing selection atomicity, invalid destination alignment, invalid arguments and independent ready-state propagation.
