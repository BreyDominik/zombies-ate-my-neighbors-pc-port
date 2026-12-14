#include "runtime_actor_pair.h"

#include "port/oam.h"
#include "port/thread.h"

#include <stddef.h>

static bool scheduler_slot_valid(int scheduler_slot) {
  return scheduler_slot >= 0 &&
         scheduler_slot < THREAD_SPAWN_LOW_SLOTS * 2 &&
         scheduler_slot % 2 == 0;
}

static bool actor_record_valid(uint16_t record) {
  return record >= W_ACTOR_SLOTS && record <= ACTOR_SLOT_LAST &&
         (record - W_ACTOR_SLOTS) % ACTOR_SLOT_STRIDE == 0;
}

static PlayerRuntimeActorPairResult list_membership(
    const Wram *wram, uint16_t player_record, uint16_t weapon_record) {
  bool player_found = false;
  bool weapon_found = false;
  uint16_t record = wram_r16(wram, W_ACTOR_LIST_HEAD);
  size_t visited = 0u;

  while (record != 0u) {
    if (!actor_record_valid(record) || visited >= ACTOR_SLOT_COUNT)
      return PLAYER_RUNTIME_ACTOR_PAIR_ERROR_CORRUPT_ACTOR_LIST;
    if (record == player_record) player_found = true;
    if (record == weapon_record) weapon_found = true;
    record = wram_r16(wram, (uint32_t)record + ACTOR_NEXT);
    ++visited;
  }

  return player_found && weapon_found
             ? PLAYER_RUNTIME_ACTOR_PAIR_OK
             : PLAYER_RUNTIME_ACTOR_PAIR_ERROR_RECORD_NOT_LINKED;
}

PlayerRuntimeActorPairResult player_runtime_validate_actor_pair(
    const Wram *wram, int scheduler_slot, uint16_t player_record,
    uint16_t weapon_record) {
  if (wram == NULL) return PLAYER_RUNTIME_ACTOR_PAIR_ERROR_NULL_ARGUMENT;
  if (!scheduler_slot_valid(scheduler_slot))
    return PLAYER_RUNTIME_ACTOR_PAIR_ERROR_INVALID_THREAD_SLOT;
  if ((wram_r16(wram, W_THREAD_WAIT + (uint32_t)scheduler_slot) &
       0x8000u) == 0)
    return PLAYER_RUNTIME_ACTOR_PAIR_ERROR_THREAD_NOT_LIVE;
  if (!actor_record_valid(player_record) ||
      !actor_record_valid(weapon_record))
    return PLAYER_RUNTIME_ACTOR_PAIR_ERROR_INVALID_RECORD;
  if (player_record == weapon_record)
    return PLAYER_RUNTIME_ACTOR_PAIR_ERROR_RECORD_ALIAS;

  const uint16_t player_flags =
      wram_r16(wram, (uint32_t)player_record + ACTOR_FLAGS);
  const uint16_t weapon_flags =
      wram_r16(wram, (uint32_t)weapon_record + ACTOR_FLAGS);
  if ((player_flags & ACTOR_ACTIVE) == 0 ||
      (weapon_flags & ACTOR_ACTIVE) == 0)
    return PLAYER_RUNTIME_ACTOR_PAIR_ERROR_RECORD_NOT_ACTIVE;

  if (wram_r16(wram, (uint32_t)player_record + ACTOR_THREAD) !=
          (uint16_t)scheduler_slot ||
      wram_r16(wram, (uint32_t)weapon_record + ACTOR_THREAD) !=
          (uint16_t)scheduler_slot)
    return PLAYER_RUNTIME_ACTOR_PAIR_ERROR_WRONG_OWNER;

  return list_membership(wram, player_record, weapon_record);
}
