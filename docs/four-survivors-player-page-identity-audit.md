# Four Survivors player-page identity and input-index audit

**Scope:** static audit of the current native player-page, weapon/item selection and player-cycle code.  
**Purpose:** identify every confirmed two-player identity dependency that blocks a safe P3/P4 player-page bootstrap.  
**Validation:** source inspection only; no ROM was inspected and no live player page was created.

## Executive result

The current player page is not parameterized for four logical players. Its setup path indexes multiple ROM tables and legacy WRAM arrays using a doubled player/side value that is valid only for the two original players. The explicit guard in `player_page_records_supported()` rejects values above 2, but removing that guard would not make the remaining lookups safe.

A second independent two-player limit remains in the legacy frontend weapon/item cycle-request queue: its storage has two entries, and its index expression folds any doubled player value into one of those two entries. A naïve P3/P4 call into that legacy API would alias P1/P2 cycle requests. Four Survivors now has a separate four-player selection-cycle queue and a native session consumer for its own Player State Store; that new path is not yet connected to the live emulated player-thread execution.

These are separate from the four-player `InputManager`, which already stores bindings and normalized frame samples for four PlayerIds. That module does not yet replace the legacy page's weapon/item selection and cycle execution path.

## 1. Player-page bootstrap contract

The existing `player_page_begin()` path:

1. Adds `PAGE_PLAYER_WEIGHT` to the global weighted spawn load.
2. Clears the page's words from offsets `0x0a` through `0x7e`.
3. Reads the legacy side from `W_SCORE_SLOT_SIDE + slot * 2`.
4. Turns on the corresponding legacy HUD panel.
5. Doubles the incoming player index and stores it in `PAGE_DP_PLAYER`.

The later `player_page_records()` routine creates the player display record and hand-weapon record, assigns the current scheduler thread as owner, initializes position/facing, assigns collision IDs, installs inventory pointers and initializes the selected weapon's metasprite data.

The runtime needs both actor records. The player record and hand-weapon record are separate resources and must remain separately owned and tracked.

## 2. Explicit two-player table dependencies

The current guard in `player_page_records_supported()` accepts only even values 0 or 2 for both side and player. It also rejects record addresses outside the audited actor-record range and checks the selected weapon representation.

The following table lookups use the page's side or player value:

| Table | Address / source | Index meaning | Current evidence |
|---|---|---|---|
| Collision identity | `PAGE_COLLIDE_IDS = 0x80fe64` | Side and player | Page code reads by both side and player; current guard allows only 0 or 2. |
| Weapon inventory base | `PAGE_INVENTORIES = 0x80d1e2` | Player | Page initialization reads a pointer using the doubled player index. |
| Item inventory base | `PAGE_ITEMS = 0x80d1e6` | Player | Page initialization reads a pointer using the doubled player index. |
| Weapon picture table | `PAGE_WEAPON_PICTURES = 0x80fd9c` | Side | Page initialization reads a pointer using the side index. |
| Weapon data table | `WEAPON_DATA_TABLES = 0x80fd9c` in `player.c` | Player | Weapon selection reads one of two words using the doubled player index. |
| Player inventory bases | `PLAYER_INVENTORY_BASES = 0x80eaa4` | Player | Weapon cycling reads one of two words using the doubled player index. |

The table addresses and index semantics are defined in `src/port/page.h` and `src/port/player.h`. The code documents two entries for the weapon-data and inventory-base tables. No source evidence currently establishes valid P3/P4 entries or collision identities.

The fact that a ROM address is adjacent to another table does not establish additional entries. No new table bounds or P3/P4 IDs are inferred here.

## 3. Legacy WRAM arrays and per-frame identity

The page's doubled player index is also used to access the original two-player WRAM state:

- selected weapon: `W_PLAYER_WEAPON + player`;
- selected item: `W_PLAYER_ITEM + player`;
- weapon and item inventory pointers;
- raw input and direction words: `W_JOY_RAW + player` and `W_JOY_DIR + player`;
- score, health, lives and other legacy player state.

The native player-frame code reads the doubled player index from its own direct page and uses it to address these legacy arrays. The player thread also carries state in its own scheduler-assigned direct page. The logical PlayerId must therefore not be treated as a scheduler slot, a direct-page address, an actor-record offset or a collision ID.

The four-player native state store is the appropriate source of truth for P1–P4. The two-player WRAM representation should remain a compatibility projection for P1/P2 only until every relevant legacy consumer has a verified adapter.

## 4. Two-entry frontend cycle queue

At the end of `src/port/player.c`, the native frontend cycle queue is declared as:

- `psn_cycle[2][2]`: two players, two cycle categories (weapon and item);
- `psn_cycle_ttl[2]`: one expiry counter per legacy player.

The request and lookup functions derive the queue index with:

```c
(player >> 1) & 1u
```

This maps doubled player values 0 and 2 to the two entries. Any hypothetical doubled values 4 and 6 fold back onto those same entries. Thus P3/P4 requests would alias P1/P2 rather than remain independent.

The queue is frontend-side transient state, not the persistent inventory itself. It must not be expanded by changing only the array dimensions: callers, page indices, player-frame consumers, and the queue's save/restore structure must be audited together.

The Four Survivors `InputManager` has four independent `InputPlayerBinding` entries and an `InputFrame` with four normalized samples. Its normalized actions feed a separate four-player selection-cycle queue. `four_survivors_session_apply_selection_cycles()` consumes pending weapon/item requests and applies them to each active player's native inventory state, skipping empty slots and wrapping at either end. This path remains separate from the legacy two-player queue and is not yet connected to the live emulated player-thread execution.

## 5. Safe integration consequences

1. Keep the original `player_page_begin()`, `player_page_records()`, `player_state_normal()` and original P1/P2 cycle queue behavior unchanged for legacy sessions.
2. Do not remove the `player_page_records_supported()` guard or pass 4/6 into the existing ROM table lookups.
3. Define a native supplemental-player identity profile only after the required metasprite, collision classification, inventory, item and weapon-data sources are identified and validated.
4. Give P3/P4 native selection/inventory state and a four-entry action queue; do not route them through two-entry legacy tables. The separate Four Survivors queue and session-level inventory consumer are implemented; live player-thread wiring remains outstanding.
5. Keep logical PlayerId, legacy doubled player index, scheduler slot, direct page, player actor record, weapon actor record and collision classification as distinct types/handles.
6. Before exposing a supplemental player as active, validate the full page contract: all required direct-page fields, both actor records, actor ownership, collision routing, initial pose, weapon metasprite and state-store binding.
7. Add tests that prove P3/P4 cannot alias P1/P2 in action queues and that invalid legacy table indices fail closed.

## 6. Validation still required

- Inspect the reference ROM's relevant tables and confirm their exact entry counts and contents for player/collision/weapon identities.
- Trace the player thread's complete initialization and teardown, including all direct-page fields read by the emulated stretches.
- Determine how the original two-player input arrays are populated and whether any shared input path reads beyond the two documented entries.
- Trace all weapon/item cycle-request call sites and connect the native Four Survivors selection consumer to the eventual supplemental player-thread frame path; preserve the legacy two-player queue unchanged.
- Validate the complete native supplemental-player page against actual gameplay, including weapon switching, item switching, pickup, firing, collision, death and respawn.

## Conclusion

The present engine supports two fully initialized original player pages, not four. Four-player PlayerId and InputManager abstractions are necessary groundwork, but they do not authorize indexing the original ROM tables or WRAM arrays with P3/P4. The next engine integration must introduce a native supplemental-player page and action path with explicit asset/identity configuration, while preserving the original two-player route.
