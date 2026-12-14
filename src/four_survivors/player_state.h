#ifndef ZAMN_FOUR_SURVIVORS_PLAYER_STATE_H
#define ZAMN_FOUR_SURVIVORS_PLAYER_STATE_H

#include "player_manager.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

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

/* The caller supplies initial values; this module defines no game-specific defaults or caps. */
void player_state_store_init(PlayerStateStore *store);
PlayerStateResult player_state_initialize(PlayerStateStore *store, PlayerId id,
                                          uint64_t initial_score,
                                          uint32_t initial_lives);
PlayerStateResult player_state_clear(PlayerStateStore *store, PlayerId id);

const PlayerState *player_state_get(const PlayerStateStore *store, PlayerId id);
PlayerStateResult player_state_set_score(PlayerStateStore *store, PlayerId id,
                                         uint64_t score);
PlayerStateResult player_state_add_score(PlayerStateStore *store, PlayerId id,
                                         uint64_t amount);
PlayerStateResult player_state_set_lives(PlayerStateStore *store, PlayerId id,
                                         uint32_t lives);
PlayerStateResult player_state_gain_lives(PlayerStateStore *store, PlayerId id,
                                          uint32_t amount);
PlayerStateResult player_state_lose_life(PlayerStateStore *store, PlayerId id);

#ifdef __cplusplus
}
#endif

#endif
