# Transactional four-player runtime bootstrap

## Purpose

`runtime_bootstrap.*` defines the lifecycle boundary between the native Four Survivors session/state modules and a future engine-specific player actor creator. It does not allocate scheduler slots, direct pages or OAM records itself. Instead, it requires a narrow engine adapter to return the actual handles after successful creation.

## Resource-capacity preflight

`runtime_capacity.*` performs a read-only check before an engine adapter attempts allocation. It counts free entries in the first 15 low-priority scheduler slots, active/free records across all 32 OAM actor slots, the global live-thread count and the weighted `W_SPAWN_LOAD` ledger. For each requested player it budgets one low-priority thread, two actor records (player plus hand weapon) and `PAGE_PLAYER_WEIGHT` (28). It accepts exact ceiling values of 18 live threads and 138 weighted load, matching the admission comparisons: the limit is refused when the pre-spawn value is already at the ceiling. Eight ROM-free tests cover exact boundaries, each independent exhaustion condition, existing low-slot accounting and the guarantee that the preflight does not mutate WRAM.

This is a snapshot, not a reservation. The caller must serialize preflight with allocation; another actor/thread spawn between the check and engine creation can invalidate the result. It also cannot prove that a legacy player page or P3/P4 identity tables are valid.

## Start transaction

1. Register the logical player and initialize score/lives/gameplay state through `FourSurvivorsSession`.
2. Ask the engine adapter to create the player runtime and return the scheduler slot, direct page, player display record and hand-weapon display record.
3. The engine adapter's create operation must be atomic: on failure it must leave no resources allocated.
4. Validate and retain all four handles in `PlayerRuntimeRegistry`.
5. Activate the logical player only after the runtime is created and bound.

If handle validation or binding fails, the bootstrap asks the engine adapter to destroy the newly created runtime and unregisters the logical player. If destruction fails, it retains the exact handles and registered state so teardown can be retried rather than losing ownership of live resources.

After `thread_spawn_low()` returns, the adapter can use `player_runtime_capture_spawned_thread()` to verify and capture the real direct-page address from the new thread's stack frame, cross-checking it against the ROM's per-slot stack and direct-page tables. This prevents reconstructing the direct page from PlayerId or assuming a slot-to-page formula.

## Stop transaction

1. Deactivate the logical player, which also clears its current input sample.
2. Ask the engine adapter to release the player and weapon actor records and the scheduler/direct-page resources.
3. Only after successful engine teardown, unbind the exact four-handle tuple.
4. Unregister the logical player and clear its state stores.

If engine teardown fails, the player remains registered but inactive, and the registry retains the binding. A later stop call retries destruction with the same handles. The module never unbinds resources that the engine has not confirmed as released.

## Engine adapter contract

- `create(context, player, handles)`: return true only after all four handles exist and the player actor's engine-side setup is complete. Return false only after internally rolling back every partial allocation.
- `destroy(context, player, handles)`: return true only after every resource represented by the handle tuple has been released. A false result must leave the still-live resources valid for a later retry.
- The adapter must use actual allocation return values; it must never derive scheduler, direct-page or actor-record handles from PlayerId.
- All callbacks run synchronously on the caller's engine thread. The caller serializes access to the session, registry and bootstrap.

## Validation boundary

Seven ROM-free tests use a mock engine adapter to cover successful start/stop, atomic create failure, invalid and aliased handles, retry after failed teardown and orphan cleanup, four independent players and invalid/duplicate lifecycle calls.

This is a tested transaction coordinator, not a live player creator. The real adapter still needs to implement player thread creation, direct-page setup, both actor allocations, collision/metasprite initialization and reverse-order teardown against the port's engine/ROM boundary. It is deliberately not connected to `players_begin()` until those engine operations can be implemented and validated.


## Transactional actor-pair allocation

The engine-side bootstrap can now use `player_runtime_allocate_actor_pair()` after it has created and entered the correct live scheduler thread. The helper reserves the player display record and hand-weapon record through the port's native actor allocator, captures the returned offsets, and assigns the current scheduler task as owner. It fails closed when the thread is invalid, inactive or not the current task.

If only one actor record remains free, the helper allocates the first and then rolls it back when the second allocation fails. The rollback uses the original owner-checked actor-free routine and verifies that the record is inactive and absent from the actor list before reporting ordinary capacity exhaustion. A rollback that cannot be verified is reported distinctly.

This helper does not initialize actor graphics, collision identity, positions or player-page direct-page fields. The caller must perform those steps using verified per-player profile data before binding the pair as a playable player.
