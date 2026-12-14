#include "spawn_clearance.h"

#include <limits.h>

static uint64_t saturating_add_u64(uint64_t a, uint64_t b) {
  return UINT64_MAX - a < b ? UINT64_MAX : a + b;
}

static uint64_t square_i64(int64_t value) {
  const uint64_t magnitude =
      value < 0 ? (uint64_t)(-value) : (uint64_t)value;
  if (magnitude != 0u && magnitude > UINT64_MAX / magnitude)
    return UINT64_MAX;
  return magnitude * magnitude;
}

static uint64_t distance_squared(int32_t ax, int32_t ay,
                                 int32_t bx, int32_t by) {
  return saturating_add_u64(square_i64((int64_t)ax - bx),
                            square_i64((int64_t)ay - by));
}

static uint64_t radius_squared(uint32_t a, uint32_t b) {
  const uint64_t radius = (uint64_t)a + (uint64_t)b;
  if (radius != 0u && radius > UINT64_MAX / radius)
    return UINT64_MAX;
  return radius * radius;
}

PlayerSpawnClearanceResult player_spawn_check_dynamic_clearance(
    int32_t x, int32_t y, uint32_t candidate_radius,
    const PlayerSpawnObstacle *obstacles, size_t obstacle_count,
    PlayerSpawnClearance *clearance) {
  if (clearance == NULL || (obstacle_count != 0u && obstacles == NULL))
    return PLAYER_SPAWN_CLEARANCE_ERROR_NULL_ARGUMENT;

  *clearance = (PlayerSpawnClearance){true, 0u, 0u, UINT64_MAX};
  for (size_t i = 0; i < obstacle_count; ++i) {
    const PlayerSpawnObstacle *obstacle = &obstacles[i];
    if (!obstacle->active || !obstacle->blocks_spawn) continue;

    ++clearance->checked_obstacles;
    const uint64_t distance =
        distance_squared(x, y, obstacle->x, obstacle->y);
    if (distance < clearance->nearest_distance_squared)
      clearance->nearest_distance_squared = distance;

    if (distance <= radius_squared(candidate_radius, obstacle->radius)) {
      clearance->clear = false;
      ++clearance->blocking_obstacles;
    }
  }
  return PLAYER_SPAWN_CLEARANCE_OK;
}

PlayerSpawnClearanceResult player_spawn_candidate_set_dynamic_safety(
    PlayerSpawnCandidate *candidate, uint32_t candidate_radius,
    const PlayerSpawnObstacle *obstacles, size_t obstacle_count,
    PlayerSpawnClearance *clearance) {
  if (candidate == NULL) {
    if (clearance != NULL)
      *clearance = (PlayerSpawnClearance){false, 0u, 0u, UINT64_MAX};
    return PLAYER_SPAWN_CLEARANCE_ERROR_NULL_ARGUMENT;
  }

  candidate->actors_clear = false;
  const PlayerSpawnClearanceResult result =
      player_spawn_check_dynamic_clearance(
          candidate->x, candidate->y, candidate_radius,
          obstacles, obstacle_count, clearance);
  if (result != PLAYER_SPAWN_CLEARANCE_OK) return result;
  candidate->actors_clear = clearance->clear;
  return PLAYER_SPAWN_CLEARANCE_OK;
}
