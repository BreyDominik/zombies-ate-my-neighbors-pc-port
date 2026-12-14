#include "runtime_actor_allocator.h"

#include "port/oam.h"
#include "port/thread.h"

#include <stddef.h>

static bool scheduler_slot_valid(int slot) {
  return slot >= 0 && slot < THREAD_SPAWN_LOW_SLOTS * 2 && (slot & 1) == 0;
}


static bool actor_list_valid(const Wram *wram) {
  bool seen[ACTOR_SLOT_COUNT] = {false};
  uint16_t record = wram_r16(wram, W_ACTOR_LIST_HEAD);
  size_t visited = 0u;
  while (record != 0u) {
    if (record < W_ACTOR_SLOTS || record > ACTOR_SLOT_LAST ||
        (record - W_ACTOR_SLOTS) % ACTOR_SLOT_STRIDE != 0 ||
        visited >= ACTOR_SLOT_COUNT)
      return false;
    const size_t index = (record - W_ACTOR_SLOTS) / ACTOR_SLOT_STRIDE;
    if (seen[index] ||
        (wram_r16(wram, (uint32_t)record + ACTOR_FLAGS) & ACTOR_ACTIVE) == 0)
      return false;
    seen[index] = true;
    record = wram_r16(wram, (uint32_t)record + ACTOR_NEXT);
    ++visited;
  }
  for (size_t i = 0; i < ACTOR_SLOT_COUNT; ++i) {
    const uint16_t at =
        (uint16_t)(W_ACTOR_SLOTS + i * ACTOR_SLOT_STRIDE);
    const bool active =
        (wram_r16(wram, (uint32_t)at + ACTOR_FLAGS) & ACTOR_ACTIVE) != 0;
    if (active != seen[i]) return false;
  }
  return true;
}

static bool record_is_active(const Wram *wram, uint16_t record) {
  return (wram_r16(wram, (uint32_t)record + ACTOR_FLAGS) & ACTOR_ACTIVE) != 0;
}

static bool actor_list_contains_or_is_invalid(const Wram *wram,
                                                  uint16_t record) {
  uint16_t at = wram_r16(wram, W_ACTOR_LIST_HEAD);
  for (size_t visited = 0; at != 0; ++visited) {
    if (at == record) return true;
    if (visited >= ACTOR_SLOT_COUNT || at < W_ACTOR_SLOTS ||
        at > ACTOR_SLOT_LAST ||
        ((at - W_ACTOR_SLOTS) % ACTOR_SLOT_STRIDE) != 0)
      return true;
    at = wram_r16(wram, (uint16_t)(at + ACTOR_NEXT));
  }
  return false;
}

static bool rollback_record(Wram *wram, uint16_t record,
                            uint16_t original_list_head) {
  SlotFreeRegs freed;
  actor_slot_free(wram, record, 0, 0, 0, &freed);
  return !record_is_active(wram, record) &&
         wram_r16(wram, W_ACTOR_LIST_HEAD) == original_list_head &&
         !actor_list_contains_or_is_invalid(wram, record) &&
         actor_list_place(wram, record) == -2;
}

PlayerRuntimeActorAllocatorResult player_runtime_allocate_actor_pair(
    Wram *wram, int scheduler_slot, uint16_t caller_db,
    PlayerRuntimeActorAllocation *allocation) {
  if (wram == NULL || allocation == NULL)
    return PLAYER_RUNTIME_ACTOR_ALLOCATOR_ERROR_NULL_ARGUMENT;
  allocation->player_record = 0;
  allocation->weapon_record = 0;

  if (!scheduler_slot_valid(scheduler_slot))
    return PLAYER_RUNTIME_ACTOR_ALLOCATOR_ERROR_INVALID_THREAD_SLOT;
  if ((wram_r16(wram, W_THREAD_WAIT + (uint32_t)scheduler_slot) &
       0x8000u) == 0)
    return PLAYER_RUNTIME_ACTOR_ALLOCATOR_ERROR_THREAD_NOT_LIVE;
  if (wram_r16(wram, W_SCHED_CUR_TASK) != (uint16_t)scheduler_slot)
    return PLAYER_RUNTIME_ACTOR_ALLOCATOR_ERROR_NOT_CURRENT_THREAD;
  if (!actor_list_valid(wram))
    return PLAYER_RUNTIME_ACTOR_ALLOCATOR_ERROR_CORRUPT_ACTOR_LIST;

  const uint16_t owner = (uint16_t)scheduler_slot;
  const uint16_t original_list_head = wram_r16(wram, W_ACTOR_LIST_HEAD);
  SlotAllocRegs player;
  actor_slot_alloc(wram, caller_db, &player);
  if (player.c)
    return PLAYER_RUNTIME_ACTOR_ALLOCATOR_ERROR_NO_RECORDS;
  wram_w16(wram, (uint32_t)player.a + ACTOR_THREAD, owner);

  SlotAllocRegs weapon;
  actor_slot_alloc(wram, caller_db, &weapon);
  if (weapon.c) {
    if (rollback_record(wram, player.a, original_list_head))
      return PLAYER_RUNTIME_ACTOR_ALLOCATOR_ERROR_NO_RECORDS;
    allocation->player_record = player.a;
    return PLAYER_RUNTIME_ACTOR_ALLOCATOR_ERROR_ROLLBACK_FAILED;
  }
  wram_w16(wram, (uint32_t)weapon.a + ACTOR_THREAD, owner);

  allocation->player_record = player.a;
  allocation->weapon_record = weapon.a;
  return PLAYER_RUNTIME_ACTOR_ALLOCATOR_OK;
}
