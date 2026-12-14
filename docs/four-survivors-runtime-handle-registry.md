# Player runtime handle registry

## Purpose

The engine allocates four distinct resources for a live player:

- a scheduler slot returned by `thread_spawn_low`;
- a direct-page address obtained from the scheduler's ROM-backed thread tables;
- the player's display-record offset returned by the OAM allocator;
- the separate hand-weapon display-record offset, also returned by the OAM allocator.

These are runtime handles, not values derivable from logical PlayerId. The registry retains the actual values after the engine has allocated them and rejects aliasing between players.

Both actor records must be retained independently. The original `player_page_records()` path initializes a player record and a separate weapon record; tracking only the visible player record would lose ownership of the second allocation.

## Validated geometry

- Low-priority player-thread allocation scans 15 slots and returns doubled byte offsets 0 through 28, inclusive.
- Actor display records begin at WRAM offset `0x185e`, with 32 records of `0x14` bytes. Valid record offsets therefore run from `0x185e` through `0x1aca`, inclusive, at that stride. Each player consumes two records (player and hand weapon), so four players require eight of the 32 records before accounting for enemies, projectiles and other actors.
- Direct-page addresses are treated as opaque 16-bit aligned values. The registry does not derive them from scheduler slots or player IDs.

## Capturing the player thread's actual direct page

`runtime_thread_handle.*` provides a read-only capture helper for the result of `thread_spawn_low(..., PLAYER_THREAD, ...)`. Given the returned doubled scheduler-slot offset, it verifies that the slot is live, that its recorded entry and bank are the player-thread entry `$80:CDF4`, that the saved initial stack pointer matches the ROM's per-slot stack table, and that the direct-page value in the new thread's stack frame matches the ROM's per-slot direct-page table. It also checks the audited low-slot direct-page range/alignment. Six synthetic-ROM tests cover slot zero and a nonzero slot, inactive/invalid slots, wrong thread entry, stack/direct-page mismatch, missing tables and invalid arguments. The helper captures rather than derives the direct page; it does not create the thread or make the player body native.

## Validating the player/weapon actor pair

`runtime_actor_pair.*` validates the two returned actor-record offsets against live WRAM before they are bound: the scheduler slot must still be live, both offsets must be aligned members of the 32-record array, both records must carry the active flag, both `ACTOR_THREAD` fields must equal the exact scheduler-slot offset, and both records must be reachable from `W_ACTOR_LIST_HEAD`. The list walk is bounded to 32 entries and fails closed on invalid links or cycles. Seven synthetic-WRAM tests cover valid ownership, invalid/inactive threads, invalid/aliased/inactive records, foreign ownership, unlinked records and corrupt lists. This validates ownership and list membership; it does not initialize player behavior or collision semantics.

## Lifecycle contract

1. The engine creates the player thread and captures the actual scheduler slot.
2. The engine obtains the direct-page address from the actual thread allocation/runtime table.
3. The actor's own thread allocates its display record and captures the returned record offset.
4. Only after all three handles exist does the caller bind them to the logical PlayerId.
5. If any allocation fails, the caller must unwind already-created resources before exposing the player as runtime-bound.
6. During teardown, the engine must first free the actor record through its owner thread and terminate/release the scheduler thread using the real scheduler lifecycle. Only after successful teardown should it call registry unbind with all three exact handles.

The registry's unbind operation compares all handles. A stale teardown request cannot erase a newer binding that reused the same logical PlayerId.

## Safety properties

- Rejects scheduler slots outside the low-spawn range or with invalid alignment.
- Rejects direct-page addresses that are not word-aligned.
- Rejects actor record offsets outside the audited 32-record array or not on a record boundary.
- Prevents two logical players from sharing a scheduler slot, direct page or actor record.
- Does not modify an existing binding if a duplicate or invalid bind is attempted.
- Does not permit stale handle tuples to unbind a current player.

## Explicit non-goals

This module does not allocate or free engine resources, read/write WRAM, start threads, create actors, configure collision IDs, draw OAM, or provide a native player-thread entry point. It is an ownership registry for a future engine adapter, not evidence that P3/P4 actors can already run.

## Tests

Seven ROM-free tests cover binding both actor records, invalid handles, cross-role alias prevention, duplicate identity, stale teardown, invalid arguments and reverse ownership resolution from scheduler/actor handles. The headless workflow compiles with warnings as errors and runs the tests without SDL or a ROM.


## Resolving collision/runtime ownership

The registry also exposes read-only owner lookups for an actual scheduler slot or actor display-record offset. Actor-record resolution accepts either the player's display record or its separately allocated hand-weapon record and returns the owning logical PlayerId. These lookups use the exact handles captured from engine allocation; they do not infer PlayerId from a legacy collision ID, doubled player index, slot order or actor-record arithmetic. Unknown, inactive/unbound and malformed handles fail closed. This gives future native collision/score attribution a safe bridge from an engine-owned record to the Four Survivors player state, without inventing P3/P4 collision classifications.