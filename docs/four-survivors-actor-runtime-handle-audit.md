# Actor, thread and player runtime-handle audit

## Evidence-backed structures

### Logical player identity

The Four Survivors `PlayerId` enum is stable and dense: P1=0, P2=1, P3=2, P4=3. It is an application-level identity. It is not an SNES port number, scheduler slot, direct-page address, actor display-record address, OAM index or collision classification.

The original player thread's `PLAYER_DP_INDEX` is stored at direct-page offset `0x0e` and is a doubled legacy player index: P1=0, P2=2. The collision interface documents the corresponding `ACTOR_DP_PLAYER` convention as already doubled.

### Scheduler thread

- The scheduler has 24 slots.
- `thread_spawn_low` searches the first 15 slots and returns a byte offset in the thread tables: 0, 2, ..., 28.
- The returned value is a scheduler slot index in the port's doubled table convention; it is not a PlayerId.
- `thread_begin_in` reads the slot's initial stack pointer and direct page from ROM tables `THREAD_SP_TABLE` and `THREAD_DP_TABLE`, then copies five words from the caller's direct page into the new thread's page.
- `players_begin` currently loops over two players, seeds the spawn page with level coordinates and player identity, and calls `thread_spawn_low` for the original player-thread entry `$80:CDF4`.
- The player-thread body and the full actor initialization sequence are not a native four-player implementation in the current port.

### Actor display records

- The OAM subsystem manages 32 display records at WRAM offset `0x185e`, each `0x14` bytes.
- `actor_slot_alloc` allocates a display record independently from the scheduler thread and links it into `W_ACTOR_LIST_HEAD`.
- The display record's `ACTOR_THREAD` field is at offset `0x0c` and stores the owning scheduler slot in doubled table form. Collision dispatch uses this to find the thread whose handler should run.
- `ACTOR_COLLIDE_ID` at offset `0x0e` is a collision classification/side. It is not a logical player identity.
- The display record address, scheduler slot, and direct page are therefore three distinct runtime handles with separate allocation/lifetime rules.

## Consequences for Four Survivors

1. Do not compute scheduler slots, direct pages or actor record addresses from `PlayerId`.
2. A future `PlayerRuntimeBinding` must retain actual handles returned/established by runtime allocation: logical PlayerId, scheduler slot, direct-page address, actor display-record address, and lifecycle/validity state.
3. Allocation must be transactional: if a player thread is created but its actor record cannot be allocated, the partial thread must be unwound; likewise, an actor record must not outlive its owning thread.
4. Releasing a player must free the actor display record through its ownership check and terminate/release the corresponding scheduler thread through the actual thread lifecycle path. Neither operation can be simulated by changing the logical PlayerId.
5. Four active player pages would consume four of the first 15 low-spawn slots and add four player-page weights to the scheduler census. This still needs runtime profiling alongside ordinary actor spawns.
6. Existing player pages use only two values for `PLAYER_DP_INDEX`. P3/P4 cannot simply write 4 and 6 and expect legacy routines to index four-player state; every consumer of the doubled index and every A/B-specific routine must be migrated or adapted.
7. Existing display-record capacity is 32, independent of the 24 scheduler threads. The actual available headroom for four players must be measured under real level activity; no capacity increase is justified by static constants alone.

## Current integration blocker

The interactive frontend's `tick_input` applies a movie and returns early when a movie is active. Otherwise it polls pads, combines keyboard input, cycles and twin-stick aim, then writes exactly `MOVIE_PORTS` SNES input ports. The original `MOVIE_PORTS` remains 2.

The level-start path and player-thread body are still substantially part of the emulated ROM. The native port has not yet replaced that lifecycle with a four-player-aware runtime. Therefore, the isolated Input Manager and Player State modules cannot currently be connected to live P3/P4 actors by adding a call in `tick_input` alone.

A runtime integration phase must first establish native ownership of player-thread creation/update/teardown and a safe actor-record lifecycle, or otherwise prove an equivalent interception point. Until then, keep the compatibility adapter metadata-only and preserve the original movie path.

## Verification status

This document is a static source audit. It does not claim that player threads or actor records for P3/P4 have been created, that their collision handlers can address them, or that the 32-record/24-thread capacities are sufficient in live gameplay.
