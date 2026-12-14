#ifndef FOUR_SURVIVORS_PLAYER_STATE_H
#define FOUR_SURVIVORS_PLAYER_STATE_H

#include "four_survivors/player_manager.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
  uint64_t score;
  uint32_t lives;
  bool initialized;
} PlayerState;

typedef struct {
  PlayerState slots[PLAYER_MANAGER_CAPACITY];
} PlayerStateStore;

typedef enum {
  PLAYER_STATE_OK = 0,
  PLAYER_STATE_ERROR_NULL_ARGUMENT,
  PLAYER_STATE_ERROR_INVALID_ID,
  PLAYER_STATE_ERROR_ALREADY_INITIALIZED,
  PLAYER_STATE_ERROR_NOT_INITIALIZED,
  PLAYER_STATE_ERROR_SCORE_OVERFLOW,
  PLAYER_STATE_ERROR_LIVES_OVERFLOW,
  PLAYER_STATE_ERROR_NO_LIVES
} PlayerStateResult;

// Initial values are supplied by the caller; no game-specific defaults or
// life cap are embedded in this storage primitive.
void player_state_store_init(PlayerStateStore* store);
PlayerStateResult player_state_initialize(PlayerStateStore* store, PlayerId id,
                                           uint64_t initial_score,
                                           uint32_t initial_lives);
PlayerStateResult player_state_clear(PlayerStateStore* store, PlayerId id);
const PlayerState* player_state_get(const PlayerStateStore* store, PlayerId id);
PlayerStateResult player_state_set_score(PlayerStateStore* store, PlayerId id,
                                         uint64_t score);
PlayerStateResult player_state_add_score(PlayerStateStore* store, PlayerId id,
                                         uint64_t amount);
PlayerStateResult player_state_set_lives(PlayerStateStore* store, PlayerId id,
                                         uint32_t lives);
PlayerStateResult player_state_gain_lives(PlayerStateStore* store, PlayerId id,
                                          uint32_t amount);
PlayerStateResult player_state_lose_life(PlayerStateStore* store, PlayerId id);

#endif
