# Four-player audit: individual gameplay state

**Scope:** static inspection of the native C port and its documented WRAM model.  
**Purpose:** define the migration boundary for health, equipment, inventory, score, lives and rescued-neighbour accounting.  
**Validation status:** no runtime four-player implementation or ROM inspection is claimed.

## 1. Current state model

The port deliberately preserves the SNES WRAM layout so native routines can be compared byte-for-byte with the reference core. Four Survivors should not enlarge or repurpose these legacy addresses by assuming that adjacent words are free. Introduce a native P1–P4 state store and explicit adapters for the two legacy player sides.

## 2. Confirmed per-player fields

| Field | Legacy address | Current cardinality | Representation / notes |
|---|---:|---:|---|
| Health | `0x1cb8` | 2 words | Current health; HUD table supports 0–10. |
| Selected weapon | `0x1cbc` | 2 words | `0xffff` means none selected. |
| Selected item | `0x1cc0` | 2 words | `0xffff` means none selected. |
| Weapon inventory | `0x1ccc` | 2 × 14 words | BCD counters; per-player stride `0x20`; weapon counter ceiling documented as `0x0999`. |
| Item inventory | `0x1d0c` | 2 × 12 words | BCD counters; per-player stride `0x20`; item counter ceiling documented as `0x0099`. |
| Score | `0x1e72` | 2 × 32-bit BCD values | Four-byte stride; score routine maps a side to one of two score slots. |
| Lives | `0x1d4c` | 2 words | Legacy capped-life counters; documented gameplay cap is five. |
| Rescued neighbours | `0x1f9c` | 2 words | One word per legacy player; used in level progression and level-end accounting. |

Evidence is in `src/port/wram.h`, `src/port/player.h`, `src/port/score.c`, `src/port/hud.h`, `src/port/player_frame.h` and `src/port/level_end.h`.

## 3. Consequences for the native P1–P4 model

1. **Health must be independent.** The current HUD reads two health words and assumes the maximum value used by the health-bar table is ten. A native store should keep health in a clearly defined numeric representation; conversion and clamping belong in the legacy adapter/game rules, not in an unchecked WRAM stride extension.
2. **Equipment selection and inventory are separate state.** Weapon selection is a word with a `0xffff` empty sentinel. Weapon inventory has fourteen BCD counters. Item selection is a separate word, with twelve BCD counters. A native API should distinguish selected slot from owned quantity.
3. **Do not copy BCD into native gameplay state.** The legacy score and inventory routines perform decimal-mode arithmetic. Native state should use ordinary integer quantities and convert only at the compatibility boundary. The adapter must validate ranges before encoding BCD.
4. **Score slot is not the same as player identity.** `score_add()` receives a legacy side (0 or 2), searches `W_SCORE_SLOT_SIDE`, and writes one of two 32-bit BCD counters. P3/P4 must not be routed into this two-entry lookup.
5. **Lives have legacy rules beyond storage.** The original game caps lives at five and may award a neighbour, a life or points at a 40,000-point threshold. Do not bake those legacy rules into the generic state container until Four Survivors explicitly adopts them.
6. **Rescue accounting needs a native four-entry source of truth.** The two legacy words at `0x1f9c` and `0x1f9e` cannot be extended to P3/P4 by writing adjacent memory. The ordinary rescue writer remains unidentified in the inspected C sources. The level-end neighbour bonus and the score-threshold neighbour award are distinct mechanisms and must not be conflated.

## 4. Recommended native state contract

Keep the existing Player State Store for score and lives as an isolated base module. Add a separate gameplay-state component or extend it only in a reviewed, versioned change. Its conceptual per-player record should cover:

- health;
- selected weapon and selected item;
- fourteen weapon quantities;
- twelve item quantities;
- rescued-neighbour count.

The native contract should use explicit field widths, named slot counts and documented sentinel values. It should not depend on WRAM offsets, SNES port numbers, BCD encoding, or the order in which physical controllers are detected.

The following decisions remain open and should be settled before implementation: whether Four Survivors preserves the original health and inventory caps; whether life and rescue bonuses follow original rules; whether score remains uncapped 32-bit BCD at the compatibility boundary; and how player removal/rejoin affects accumulated state.

## 5. Compatibility adapter boundary

Only P1/P2 can be projected into the existing two-player WRAM model. The adapter should:

- map stable PlayerId P1/P2 to the two verified legacy sides;
- encode native quantities into the exact legacy representation, including BCD where required;
- reject or explicitly handle values that cannot be represented;
- never write P3/P4 into presumed adjacent WRAM words;
- keep native P3/P4 state authoritative;
- preserve original one- and two-player behavior and movie compatibility.

A future compatibility test should round-trip each representable field and verify that out-of-range values are rejected without partial writes.

## 6. Validation still required

- Trace the ordinary rescued-neighbour write path through the caller at `$83:A1D5` and identify the exact writer of `0x1f9c/0x1f9e`.
- Verify life initialization, decrement and award paths against the ROM and the existing native code.
- Extract the actual per-level neighbour counts and start positions from all 56 level records using the user's local reference ROM.
- Test all state adapters against the reference implementation with one and two players.
- Only then enable the new four-player state path in gameplay.

No ROM, copyrighted graphics, music or other protected assets are included in this document.
