#ifndef ZAMN_FOUR_SURVIVORS_ENEMY_SPAWN_SELECT_H
#define ZAMN_FOUR_SURVIVORS_ENEMY_SPAWN_SELECT_H

#include "player_proximity.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  uint16_t index;
  int32_t x;
  int32_t y;
  bool ready;
} EnemySpawnPlace;

typedef struct {
  uint16_t place_index;
  PlayerId nearest_player;
  uint64_t distance;
  bool found;
  bool starts;
} EnemySpawnSelection;

/*
 * Select the ready place nearest to any present player using Chebyshev
 * distance. Equal place distances preserve input order. starts is true only
 * when the nearest distance is strictly below near_threshold.
 * Rest timers and scheduler capacity remain external.
 */
EnemySpawnSelection enemy_spawn_select_nearest(
    const EnemySpawnPlace *places, size_t place_count,
    const PlayerProximityCandidate players[PLAYER_MANAGER_CAPACITY],
    uint64_t near_threshold);

#ifdef __cplusplus
}
#endif

#endif
