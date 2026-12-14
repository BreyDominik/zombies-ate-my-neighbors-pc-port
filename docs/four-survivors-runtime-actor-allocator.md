# Four Survivors runtime actor-pair allocator

## Purpose

`player_runtime_allocate_actor_pair()` is the first concrete Four Survivors helper that reserves resources in the port's actual actor pool. It allocates the two display records required by the existing player-page layout: the player record and its separate hand-weapon record.

## Preconditions

- The caller supplies a scheduler slot in the audited low-priority range: doubled slot offsets 0, 2, ..., 28.
- The scheduler slot must currently be live.
- The scheduler's current-task field must identify that same slot. The allocator must run synchronously in the owning player thread, not from an unrelated frontend thread.
- The caller supplies the data-bank value expected by the original `actor_slot_alloc` routine.

## Allocation behavior

1. Validate the actor list before mutation: every link must be aligned and in range, no node may repeat, every listed record must be active, and every active record must be listed.
2. Capture the actor-list head before allocation.
3. Call the original `actor_slot_alloc` routine to reserve the player display record.
4. Set that record's ACTOR_THREAD owner to the actual scheduler slot.
5. Allocate the hand-weapon record and assign the same owner.
6. Return both actual WRAM record offsets only after both allocations succeed.
7. If the second allocation fails, free the first record and verify that it is inactive, no longer listed, and that the original actor-list head has been restored. Report a rollback failure rather than claiming success if that invariant is not met; retain the first record's handle in the output for diagnosis.

The allocator does not derive actor-record offsets from PlayerId. It returns the real records assigned by the engine.

## Deliberate limits

- Does not create the scheduler thread or direct page.
- Does not initialize player-page fields or the player's direct-page state.
- Does not assign coordinates, collision IDs, metasprite pointers, animation state, inventory, health or gameplay behavior.
- Does not bind the returned handles into `PlayerRuntimeRegistry`; the caller must do that after acquiring the real direct-page handle.
- Does not expand the 32-record actor pool or 24-thread scheduler.
- Does not create a playable P3/P4 actor by itself.

## Tests

Five synthetic-WRAM tests cover two distinct owned records, invalid/non-live/non-current scheduler slots, full-pool failure without list mutation, rollback when only one actor record is available, and rejection of corrupt actor lists before mutation. The test target is part of the headless CI suite.