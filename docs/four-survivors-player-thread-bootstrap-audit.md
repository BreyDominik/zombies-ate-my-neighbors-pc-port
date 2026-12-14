# Player thread bootstrap and actor-start audit

## Current level-start path

The native level-scene module implements `players_begin()` at `$80:8803` and `players_seed()` at `$80:8618`.

### Player thread creation

`players_begin()` currently iterates exactly two legacy player indices:

1. Checks the corresponding `W_HUD_PANEL_ON` word. A player whose panel is off is not started.
2. Reads that player's X/Y from the level record at `LEVEL_RECORDS_BANK + player * 4 + level_record`, offsets `0x2a` and `0x2c`.
3. Writes X/Y and the player index twice into the caller's spawn page at offsets `0x00`, `0x02`, `0x04`, `0x06`.
4. Calls `thread_spawn_low()` with entry `$80:CDF4`, bank `$80`, and the caller page.
5. Retains the returned scheduler slot in `PlayersBegun.slot[player]`.

The actual player-thread entry `$80:CDF4` is still ROM-executed. The native module creates the scheduler thread but does not implement the full player-thread bootstrap.

### Scheduler-created direct page

`thread_spawn_low()` searches the first 15 scheduler slots and returns a doubled byte offset from 0 through 28, or -1 when full. `thread_begin_in()` reads the stack pointer and direct-page address for that exact slot from the ROM tables `THREAD_SP_TABLE` and `THREAD_DP_TABLE`, writes the new stack frame, and copies five words from the caller's page into the new page.

The thread header documents the direct-page table as the scheduler's per-slot pages in bank $7E, beginning at $0100 with $80-byte spacing. The runtime integration must still capture the actual table value for the allocated slot rather than deriving it from PlayerId.

### Actor display record

The generic native `record_begin()` in `src/port/begin.c` can allocate a display record, set its position, clear its collision ID, and associate it with the currently running scheduler thread. `neighbour_begin()` extends that generic path with neighbour graphics, collision classification and handler registration.

There is no corresponding native `player_begin()` routine in `begin.c`. The player-specific actor record setup is therefore still on the emulated-ROM side. The existing `player_page_records()` routine documents two separate actor allocations: the player display record at `PAGE_DP_RECORD` and the hand-weapon record at `PAGE_DP_WEAPON_RECORD`. It assigns the player record's position, thread owner, collision ID and draw flag; it separately assigns the weapon record's thread owner and collision ID, then clears the weapon collision ID and may set its metasprite bank. The native weapon-selection code later reads the player's record from `ACTOR_DP_RECORD` and updates its metasprite bank, but that is not a substitute for initial actor creation.

### Player-page asset and identity tables

`player_page_records_supported()` is an explicit two-player guard: it accepts only doubled side/player values 0 or 2 and rejects record pointers outside the actor-record area. `player_page_records()` then indexes ROM-resident tables for collision IDs (`PAGE_COLLIDE_IDS`, separately by side and player), inventory bases (`PAGE_INVENTORIES`), item bases (`PAGE_ITEMS`) and weapon-picture tables (`PAGE_WEAPON_PICTURES`, by side). These tables have only the original A/B entries. Simply relaxing the guard would read unrelated ROM data for P3/P4.

The player page also retains distinct direct-page fields for the player record, weapon record, facing, selected weapon-picture table, position, weapon inventory and item inventory. A native four-player bootstrap therefore needs a native asset/identity configuration for each supplemental player and a native input/weapon/item path; it cannot be achieved by extending the current two-element WRAM index or by changing the guard alone.

## Initial state

The native `players_seed()` routine currently handles two players and initializes the original defaults documented in `level_scene.h`: health 10, two lives, selected first weapon and eighth item, 150 shots of the first weapon, and one first-aid kit. The current code's two-player loop and its existing seed-copy behavior must remain unchanged for original sessions.

Four Survivors should initialize its native Player State Store separately, using explicit game rules confirmed against the original game. It must not extend the WRAM arrays by writing hypothetical P3/P4 offsets.

## Integration prerequisites

A native player runtime bootstrap must own these operations as one transaction:

1. Choose a validated spawn location for the logical PlayerId.
2. Allocate a low-priority scheduler thread and retain the actual returned slot.
3. Obtain and retain the direct-page address selected by the scheduler's ROM table.
4. Initialize the player page's complete required fields, not merely the first five inherited words.
5. Allocate the player display record and the separate hand-weapon display record; retain both actual offsets.
6. Set the correct metasprite, both collision classifications, player handler, ownership fields and draw flags.
7. Initialize the native Player State Store and bind the scheduler slot, direct page, player record and weapon record to the logical PlayerId.
8. If any step fails, unwind every resource already acquired before exposing the player as active.

The teardown path must be equally ordered: stop player execution, free both actor records through their owning thread, release the scheduler slot through the actual thread lifecycle, then clear the runtime binding. The existing actor free routine refuses to free a record unless the current scheduler task owns it.

## Constraints and unresolved details

- The level record stores only two start-position pairs. P3/P4 need a native spawn policy based on real map collision/terrain data.
- `players_begin()` and `players_seed()` are still two-player loops.
- The player thread's ROM entry and player-specific record initialization have not been replaced by native code.
- The generic actor allocator can fail when all 32 display records are occupied; the low-priority scheduler allocator can fail when its first 15 slots are occupied.
- The global spawn-load ceiling and 18-live-thread ceiling are separate from these allocator capacities and must be profiled.
- No live P3/P4 actor has been created or tested by this audit.

## Validation status

Static source audit only. No ROM, WRAM, scheduler code, actor creation, player defaults, or original P1/P2 behavior was changed.


## Native actor-pair allocation primitive

A new Four Survivors runtime helper, `runtime_actor_allocator.*`, reserves the two OAM records required by one player page using the port's existing `actor_slot_alloc()` routine. It requires the exact live low-priority scheduler slot to be the current task, assigns that task as owner of both records, and returns the actual record offsets. It never derives actor-record addresses from PlayerId.

The operation is transactional for allocation: if no first record is available, it returns without mutation; if the first allocation succeeds but the second fails, it frees the first record through the existing owner-checked `actor_slot_free()` path before returning. A rollback failure is reported separately rather than hidden.

Five synthetic-WRAM tests cover successful pair allocation, invalid/dead/non-current scheduler handles, corrupt actor-list rejection without mutation, a full actor pool, and rollback when exactly one record remains free. Before allocating, the helper validates the entire actor list: every linked record must be in range, aligned, active and unique, and every active record must be linked. This is a resource-allocation primitive only. It does not initialize player metasprites, collision IDs, positions, direct-page fields, inventory pointers or the player thread body, and it does not make P3/P4 playable.
