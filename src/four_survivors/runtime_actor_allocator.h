#ifndef ZAMN_FOUR_SURVIVORS_RUNTIME_ACTOR_ALLOCATOR_H
#define ZAMN_FOUR_SURVIVORS_RUNTIME_ACTOR_ALLOCATOR_H

#include <stdint.h>

#include "port/wram.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  uint16_t player_record;
  uint16_t weapon_record;
} PlayerRuntimeActorAllocation;

typedef enum {
  PLAYER_RUNTIME_ACTOR_ALLOCATOR_OK = 0,
  PLAYER_RUNTIME_ACTOR_ALLOCATOR_ERROR_NULL_ARGUMENT,
  PLAYER_RUNTIME_ACTOR_ALLOCATOR_ERROR_INVALID_THREAD_SLOT,
  PLAYER_RUNTIME_ACTOR_ALLOCATOR_ERROR_THREAD_NOT_LIVE,
  PLAYER_RUNTIME_ACTOR_ALLOCATOR_ERROR_NOT_CURRENT_THREAD,
  PLAYER_RUNTIME_ACTOR_ALLOCATOR_ERROR_CORRUPT_ACTOR_LIST,
  PLAYER_RUNTIME_ACTOR_ALLOCATOR_ERROR_NO_RECORDS,
  PLAYER_RUNTIME_ACTOR_ALLOCATOR_ERROR_ROLLBACK_FAILED
} PlayerRuntimeActorAllocatorResult;

/*
 * Atomically reserve the two actor records required by a player page.
 *
 * The current scheduler task must be the supplied live low-priority thread.
 * On success both records are active, linked and owned by that thread.
 * If the second allocation fails, the first is freed before returning.
 *
 * This reserves resources only: it does not assign position, collision IDs,
 * metasprites, direct-page fields or player behavior.
 */
PlayerRuntimeActorAllocatorResult player_runtime_allocate_actor_pair(
    Wram *wram, int scheduler_slot, uint16_t caller_db,
    PlayerRuntimeActorAllocation *allocation);

#ifdef __cplusplus
}
#endif

#endif
