#include "runtime_capacity.h"

#include "port/oam.h"
#include "port/page.h"
#include "port/thread.h"

#include <string.h>

static size_t count_free_low_threads(const Wram *wram, size_t *live) {
  size_t free_count = 0u;
  *live = 0u;
  for (size_t slot = 0; slot < PLAYER_RUNTIME_LOW_THREAD_SLOTS; ++slot) {
    const uint16_t wait =
        wram_r16(wram, W_THREAD_WAIT + slot * PLAYER_RUNTIME_THREAD_SLOT_STRIDE);
    if ((wait & 0x8000u) != 0)
      ++*live;
    else
      ++free_count;
  }
  return free_count;
}

static size_t count_free_actor_records(const Wram *wram, size_t *active) {
  size_t free_count = 0u;
  *active = 0u;
  for (size_t slot = 0; slot < ACTOR_SLOT_COUNT; ++slot) {
    const uint16_t record =
        (uint16_t)(W_ACTOR_SLOTS + slot * ACTOR_SLOT_STRIDE);
    if ((wram_r16(wram, (uint32_t)record + ACTOR_FLAGS) & ACTOR_ACTIVE) != 0)
      ++*active;
    else
      ++free_count;
  }
  return free_count;
}

PlayerRuntimeCapacityResult player_runtime_capacity_check(
    const Wram *wram, size_t players_to_start,
    PlayerRuntimeCapacitySnapshot *snapshot) {
  if (snapshot == NULL) return PLAYER_RUNTIME_CAPACITY_ERROR_NULL_ARGUMENT;
  memset(snapshot, 0, sizeof *snapshot);
  snapshot->requested_players = players_to_start;
  if (wram == NULL) return PLAYER_RUNTIME_CAPACITY_ERROR_NULL_ARGUMENT;
  if (players_to_start > PLAYER_MANAGER_CAPACITY)
    return PLAYER_RUNTIME_CAPACITY_ERROR_INVALID_PLAYER_COUNT;

  snapshot->free_low_thread_slots =
      count_free_low_threads(wram, &snapshot->live_low_thread_slots);
  snapshot->free_actor_records =
      count_free_actor_records(wram, &snapshot->active_actor_records);
  snapshot->live_thread_count = wram_r16(wram, W_THREAD_COUNT);
  snapshot->spawn_load = wram_r16(wram, W_SPAWN_LOAD);
  snapshot->projected_thread_count =
      (size_t)snapshot->live_thread_count + players_to_start;
  snapshot->projected_actor_records =
      snapshot->active_actor_records + players_to_start * 2u;
  snapshot->projected_spawn_load =
      (uint32_t)snapshot->spawn_load +
      (uint32_t)players_to_start * PAGE_PLAYER_WEIGHT;

  if (snapshot->free_low_thread_slots < players_to_start)
    return PLAYER_RUNTIME_CAPACITY_ERROR_LOW_THREAD_SLOTS;
  if (snapshot->projected_thread_count > SPAWN_THREAD_MAX)
    return PLAYER_RUNTIME_CAPACITY_ERROR_THREAD_LIMIT;
  if (snapshot->free_actor_records < players_to_start * 2u)
    return PLAYER_RUNTIME_CAPACITY_ERROR_ACTOR_RECORDS;
  if (snapshot->projected_spawn_load > SPAWN_LOAD_MAX)
    return PLAYER_RUNTIME_CAPACITY_ERROR_SPAWN_LOAD;
  return PLAYER_RUNTIME_CAPACITY_OK;
}
