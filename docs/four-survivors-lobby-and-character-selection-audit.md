# Four Survivors lobby, character selection and side-assignment audit

**Scope:** static source audit of the native frontend's player-join screen, character portraits, side assignment and score ownership.
**Validation:** source inspection only. No ROM table contents were extracted and no four-player lobby was executed.

## Executive result

The original pre-game flow is explicitly two-player at every layer inspected:

- two portrait records are passed to the players' screen;
- only two controller ports are polled;
- the join loop iterates exactly two player slots;
- a Start press marks one of two HUD-side words as joined;
- the only character-selection operation swaps two character IDs;
- the portrait renderer requests exactly those two IDs;
- the game-start path seeds and creates player threads from those two HUD-side words.

This is not just a visual limitation. The selected side is reused as the identity that routes collision ownership and score attribution. Adding two more lobby portraits without a corresponding native side/score/collision model would not create functional players.

## 1. Join-screen behavior

src/port/menus.h defines exactly two page fields for portrait records (MENUS_DP_FIRST, MENUS_DP_SECOND) and MenusLog.joined[2] / pad[2].

src/port/menus.c confirms the behavior:

- players_screen_turn() iterates player = 0; player < 2.
- The second pad is inspected only if the first has not produced an actionable press.
- players_screen_join() sets W_HUD_PANEL_ON + 2 * player and hides that player's portrait.
- Once either player has joined, other non-Start presses are ignored; the remaining player cannot swap the two characters after a join.
- players_screen_blink() iterates the same two entries.
- players_screen_over() checks the OR of the two HUD words to decide whether anyone joined.
- If nobody joined, it restores the two portrait records and proceeds to the idle/demo path.

players_screen_frame_supported() only checks that the two supplied actor-record offsets are valid records. It does not provide a four-player extension point.

## 2. Character selection is a two-value swap

W_PLAYERS_CHARACTERS is at WRAM 0x1e84. players_screen_swap() reads the two words at offsets 0x1e84 and 0x1e86, swaps them, and requests the portrait redraw routine $80:9A31.

menus_portraits_first() and menus_portraits_second() each read exactly one of those two words, double the character index, and call the portrait-copy routine with screen side 0 or 2. There is no third or fourth character slot in this flow.

The native `portrait_copy_supported(x, y)` guard accepts only doubled character indices `x = 0` or `x = 4`, with portrait screen sides `y = 0` or `y = 2`. Since `portrait_ask()` doubles the selected character ID before the copy call, the two IDs accepted by this portrait path are 0 and 2. `portrait_sprites_begin()` also allocates exactly two display records, and `portrait_copy()` obtains the destination map offset from the two-entry `PORTRAIT_PLACES` table. Four Survivors has a ROM-independent selection-state helper exposing the two verified portrait IDs, with duplicate policy supplied explicitly by its caller. The existing renderer therefore does not support P3/P4 portrait positions; a separate four-position lobby renderer/layout is required.

### Portrait-copy data contract

The port's `frontend.h` identifies the original tables and copy geometry:

- `PORTRAIT_PICTURES = $9AA4`: one four-byte far pointer per portrait; the character index is doubled before the routine, so supported X offsets are 0 and 4.
- `PORTRAIT_PLACES = $9AAC`: destination map offsets indexed by doubled screen side, with only Y offsets 0 and 2 accepted.
- The table bank is supplied by the caller as DB; the copy routine reads the source far pointer from that bank.
- Copy destination begins at `PORTRAIT_MAP_AT = $6502` plus the table-provided offset.
- Each portrait copies 16 rows of 0x1A bytes, advancing the destination by 0x40 bytes per row.

The pointer/table addresses and copy dimensions are source-audited; actual pointer contents and the exact tilemap destinations still require the user's local ROM for extraction. The Four Survivors renderer reuses the verified source portrait IDs and copy dimensions with caller-owned destination offsets, while retaining the original two-position routine unchanged. Its current integration rejects destinations outside the original 0x400-byte DMA window or overlapping row spans, so it supports at most two visible portrait images. It must not index `PORTRAIT_PLACES` with y=4 or y=6, because the original guard and table only define two destinations.

### Current Four Survivors portrait-renderer boundary

The additive renderer can allocate four frame actors and produce a four-slot plan, but its image-copy helper is deliberately bounded to the source-verified 0x400-byte portrait copy region (16 rows at a 0x40-byte stride). That region supports the two original 13-tile-wide portraits side by side. A third visible portrait is rejected before any actor allocation. Four simultaneous portrait images therefore still require a separately audited larger tilemap region and VRAM transfer path; the current four-slot frame/placeholder support is not a complete four-portrait lobby.

## 3. WRAM lifetime alias: character choices become score-side ownership

W_PLAYERS_CHARACTERS (menus.h) and W_SCORE_SLOT_SIDE (wram.h) both name WRAM address 0x1e84.

This is a phase/lifetime reuse, not proof of simultaneous storage:

- Before the game starts, the menu uses the two words as selected character IDs.
- The score system later uses the same two words as side IDs. score_slot() searches the pair for side 0 or side 2 and returns score slot 0 or 2.
- score_add() drops an award when the collision side matches neither of those two entries.

The current code therefore has no four-entry score ownership table and no evidence that side IDs 4 and 6 are valid. Reusing the two menu words as a four-player character array would overwrite or conflict with the later score-side contract. Four Survivors must keep logical PlayerId (P1–P4), selected portrait character ID (0 or 2), and runtime/score ownership identity as separate concepts. Duplicate portrait choices may be permitted by the selection store, but they must never collapse two logical players into the same score or collision owner.

## 4. Game-start handoff

The downstream level-start path remains two-player:

- players_seed() loops over two HUD-side words and initializes health, lives, selected weapon/item and initial inventory for those players.
- players_begin() loops over the same two entries, reads one of the two level-record start-coordinate pairs, writes player/slot identity into the page and spawns a PLAYER_THREAD.
- The level-record format has two start-coordinate pairs only.
- The main loop and leaving-level checks aggregate two HUD-side words, two rescued counters and two player-out counters.

Consequently, expanding only the lobby or portrait drawing would create a false four-player UI without a complete gameplay handoff.

## 5. Four Survivors integration requirements

A future Four Survivors lobby should be native and separate from the original two-player menu path. It needs:

1. Four independent join states and four independent input sources, without extending MOVIE_PORTS or routing P3/P4 into SNES ports 3/4.
2. A separate four-position portrait renderer/layout. Four Survivors now has four frame actors and a caller-offset portrait-copy adapter, but the legacy 0x400-byte DMA window still limits it to two visible portrait images. A full four-image layout needs a separately validated larger WRAM map, VRAM region and DMA transfer; do not index the original two-entry destination table for P3/P4.
3. A character-selection model that keeps selected portrait IDs separate from logical player and gameplay ownership identities. The verified portrait choices are 0 and 2; duplicate-selection policy remains explicit.
4. A distinct four-player side/ownership identity model for collision attribution, score, HUD and rescue accounting. Do not invent legacy side values 4/6.
5. A four-player level-start contract. The original level record only contains two coordinate pairs, so supplemental players require a native spawn planner and validated safe candidate positions.
6. An explicit lifetime boundary between pre-game portrait selection and in-game score/side ownership. Do not treat 0x1e84 as a four-entry array merely because it held two character IDs before gameplay.
7. A compatibility adapter that leaves the original two-player menu, movie/replay and level-start behavior unchanged.

## 6. Validation still required

- Extract the portrait lookup tables (`PORTRAIT_PICTURES` and `PORTRAIT_PLACES`) and trace the in-level player sprite/metasprite path; the two portrait IDs 0 and 2 must not be treated as proof of gameplay character compatibility.
- Define and validate a native four-visible-portrait map/VRAM layout and DMA path without changing the original two-position path.
- Trace the routine at $80:9A31 and its copy job through the complete portrait asset path.
- Confirm when 0x1e84 changes from character IDs to score-side ownership and whether every menu/game transition resets it.
- Trace all collision-ID sign/side consumers and score/HUD ownership lookups before defining supplemental player identities.
- Verify a native four-player lobby, selection, spawn and score flow in the running game.

## Conclusion

The original lobby is a two-player join-and-swap flow, not a generic player-slot manager. Four Survivors now has separate four-player lobby state and four frame actors, while retaining the original menu as the unchanged two-player path. The portrait-copy adapter reuses IDs 0 and 2 but is bounded by the original 0x400-byte DMA map and therefore supports only two visible portrait images at once. A full four-image layout still needs a separately validated map/VRAM/DMA path. Duplicate policy remains a caller decision. Logical player identity must remain distinct from portrait choice and gameplay ownership. Gameplay sprite compatibility, supplemental collision identities and score ownership rules remain data/behavior questions requiring ROM-backed evidence.
