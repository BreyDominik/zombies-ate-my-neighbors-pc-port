#ifndef ZAMN_FOUR_SURVIVORS_TARGET_SELECT_H
#define ZAMN_FOUR_SURVIVORS_TARGET_SELECT_H

#include "player_manager.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PLAYER_TARGET_NONE ((PlayerId)PLAYER_MANAGER_CAPACITY)

typedef struct {
  PlayerId id;
  int32_t x;
  int32_t y;
  bool active;
  bool alive;
  bool targetable;
} PlayerTargetCandidate;

typedef struct {
  PlayerId target;
  uint64_t distance_squared;
  bool found;
} PlayerTargetResult;

/*
 * Select the nearest eligible player using squared Euclidean distance.
 * Ties resolve in stable P1-to-P4 order. If current_target is still eligible,
 * retain it unless the challenger is closer by more than switch_margin_sq.
 * Coordinates are caller-supplied world coordinates; no engine state is read.
 */
PlayerTargetResult player_target_select(
    int32_t origin_x, int32_t origin_y,
    const PlayerTargetCandidate candidates[PLAYER_MANAGER_CAPACITY],
    PlayerId current_target, uint64_t switch_margin_sq);

#ifdef __cplusplus
}
#endif

#endif
