#ifndef ZAMN_FOUR_SURVIVORS_SPAWN_CLEARANCE_H
#define ZAMN_FOUR_SURVIVORS_SPAWN_CLEARANCE_H

#include "spawn_plan.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * A caller-classified dynamic actor or hazard that may prevent a player spawn.
 * This module deliberately does not interpret collision IDs or actor classes.
 */
typedef struct {
  int32_t x;
  int32_t y;
  uint32_t radius;
  bool active;
  bool blocks_spawn;
} PlayerSpawnObstacle;

typedef struct {
  bool clear;
  size_t checked_obstacles;
  size_t blocking_obstacles;
  uint64_t nearest_distance_squared;
} PlayerSpawnClearance;

typedef enum {
  PLAYER_SPAWN_CLEARANCE_OK = 0,
  PLAYER_SPAWN_CLEARANCE_ERROR_NULL_ARGUMENT
} PlayerSpawnClearanceResult;

/*
 * Check a candidate against caller-classified dynamic blockers.
 * Touching the combined radii counts as blocked. Inactive or explicitly
 * nonblocking actors are ignored. The candidate's radius is the caller's
 * conservative player-clearance radius in the same world-space units.
 */
PlayerSpawnClearanceResult player_spawn_check_dynamic_clearance(
    int32_t x, int32_t y, uint32_t candidate_radius,
    const PlayerSpawnObstacle *obstacles, size_t obstacle_count,
    PlayerSpawnClearance *clearance);

/*
 * Fail-closed adapter for PlayerSpawnCandidate. actors_clear is cleared before
 * validation and set only when every relevant obstacle is outside the
 * combined-radius boundary. map_valid remains independently caller-owned.
 */
PlayerSpawnClearanceResult player_spawn_candidate_set_dynamic_safety(
    PlayerSpawnCandidate *candidate, uint32_t candidate_radius,
    const PlayerSpawnObstacle *obstacles, size_t obstacle_count,
    PlayerSpawnClearance *clearance);

#ifdef __cplusplus
}
#endif

#endif
