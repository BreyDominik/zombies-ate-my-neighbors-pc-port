#ifndef ZAMN_FOUR_SURVIVORS_RUNTIME_CAPACITY_H
#define ZAMN_FOUR_SURVIVORS_RUNTIME_CAPACITY_H

#include "runtime_binding.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "port/wram.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  size_t requested_players;
  size_t free_low_thread_slots;
  size_t free_actor_records;
  size_t live_low_thread_slots;
  size_t active_actor_records;
  uint16_t live_thread_count;
  uint16_t spawn_load;
  size_t projected_thread_count;
  size_t projected_actor_records;
  uint32_t projected_spawn_load;
} PlayerRuntimeCapacitySnapshot;

typedef enum {
  PLAYER_RUNTIME_CAPACITY_OK = 0,
  PLAYER_RUNTIME_CAPACITY_ERROR_NULL_ARGUMENT,
  PLAYER_RUNTIME_CAPACITY_ERROR_INVALID_PLAYER_COUNT,
  PLAYER_RUNTIME_CAPACITY_ERROR_LOW_THREAD_SLOTS,
  PLAYER_RUNTIME_CAPACITY_ERROR_THREAD_LIMIT,
  PLAYER_RUNTIME_CAPACITY_ERROR_ACTOR_RECORDS,
  PLAYER_RUNTIME_CAPACITY_ERROR_SPAWN_LOAD
} PlayerRuntimeCapacityResult;

/*
 * Conservative preflight for the legacy resource geometry:
 * - one low-priority scheduler slot per new player;
 * - two OAM actor records per player (player and hand weapon);
 * - one PAGE_PLAYER_WEIGHT charge per player.
 *
 * This only counts capacity. It does not allocate, mutate WRAM, prove that a
 * ROM-backed player thread can initialize, or make P3/P4 compatible with the
 * legacy two-player state tables.
 */
PlayerRuntimeCapacityResult player_runtime_capacity_check(
    const Wram *wram, size_t players_to_start,
    PlayerRuntimeCapacitySnapshot *snapshot);

#ifdef __cplusplus
}
#endif

#endif
