# Four-player HUD, score, radar and session-end audit

## HUD panels

The native HUD refresh path in `hud.c` is hard-coded to two sides. It refreshes P1 and P2 in separate phases, gates each panel through `W_HUD_PANEL_ON + side`, reads the two health words and the two 32-bit score slots, and uses `W_SCORE_SLOT_SIDE` to map a side to one of the two score palette/table slots.

A four-player renderer needs a native view over the Four Survivors state stores and a new layout/refresh path. It must not write hypothetical P3/P4 values into adjacent WRAM. The new `hud_snapshot.*` module exposes registered/visible state, active state, score, lives, health, rescues and selected weapon/item for P1-P4. It is a read-only model and chooses no screen layout or graphics.

## Score routing

`score.c::score_slot()` recognizes only the two values in `W_SCORE_SLOT_SIDE` and `W_SCORE_SLOT_SIDE + 2`, returning one of two score destinations. The score award path also depends on the ROM lookup table. Four Survivors needs native score ownership by PlayerId and a verified adapter for the original two-player path; it must not extend the two legacy score slots by assumption.

## Radar

`radar_frame_supported()` accepts only direct-page player selectors 0 and 2 and resolves the player record through `W_PLAYER_A_RECORD + player`. The radar's per-player page, position and visibility therefore remain P1/P2-specific. A four-player radar needs a native PlayerId-based position source and a decision about whether each player receives an individual radar or whether the interface is shared.

## Main-loop completion

`mainloop.c::anyone_playing()` ORs only the two panel-on words. The level-leaving path also ORs the two legacy rescued counters, sums only two `W_PLAYERS_OUT` words and sums only two panel-on values. Extending the player roster without replacing these aggregate conditions would produce incorrect continue/level-end behavior.

## New HUD snapshot tests

Five ROM-free tests verify empty state, independent P1/P3 values, live updates, deactivation visibility and null-argument rejection. The snapshot reads only native Four Survivors stores; it does not access WRAM or alter the original HUD.

## Remaining integration work

- Add four-player score ownership and verified legacy score translation.
- Implement four-player panel rendering, refresh scheduling, layout and palette policy.
- Extend radar source/ownership without assuming its current UI presentation.
- Replace two-player anyone-playing, all-out, rescued and level-transition aggregates with native four-player session state.
- Keep the original one/two-player code path unchanged and compare it against existing ROM/movie traces.

## Validation status

Static source audit and isolated HUD snapshot tests only. No score, HUD, radar, level-end or main-loop code was modified.
