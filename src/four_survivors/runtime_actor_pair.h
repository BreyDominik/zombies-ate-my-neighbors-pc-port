#ifndef ZAMN_FOUR_SURVIVORS_RUNTIME_ACTOR_PAIR_H
#define ZAMN_FOUR_SURVIVORS_RUNTIME_ACTOR_PAIR_H

#include <stdint.h>

#include "port/wram.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
  PLAYER_RUNTIME_ACTOR_PAIR_OK = 0,
  PLAYER_RUNTIME_ACTOR_PAIR_ERROR_NULL_ARGUMENT,
  PLAYER_RUNTIME_ACTOR_PAIR_ERROR_INVALID_THREAD_SLOT,
  PLAYER_RUNTIME_ACTOR_PAIR_ERROR_THREAD_NOT_LIVE,
  PLAYER_RUNTIME_ACTOR_PAIR_ERROR_INVALID_RECORD,
  PLAYER_RUNTIME_ACTOR_PAIR_ERROR_RECORD_ALIAS,
  PLAYER_RUNTIME_ACTOR_PAIR_ERROR_RECORD_NOT_ACTIVE,
  PLAYER_RUNTIME_ACTOR_PAIR_ERROR_WRONG_OWNER,
  PLAYER_RUNTIME_ACTOR_PAIR_ERROR_RECORD_NOT_LINKED,
  PLAYER_RUNTIME_ACTOR_PAIR_ERROR_CORRUPT_ACTOR_LIST
} PlayerRuntimeActorPairResult;

/*
 * Validate the two actual OAM records returned for a player page. Both records
 * must be active, owned by the supplied live scheduler slot, and reachable
 * from the actor-list head. No WRAM is modified.
 */
PlayerRuntimeActorPairResult player_runtime_validate_actor_pair(
    const Wram *wram, int scheduler_slot, uint16_t player_record,
    uint16_t weapon_record);

#ifdef __cplusplus
}
#endif

#endif
