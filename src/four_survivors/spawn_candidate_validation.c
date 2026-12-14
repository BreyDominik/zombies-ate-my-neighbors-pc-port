#include "spawn_candidate_validation.h"

#include <string.h>

static void invalidate_candidates(PlayerSpawnCandidate *candidates,
                                  size_t candidate_count) {
  if (candidates == NULL) return;
  for (size_t i = 0; i < candidate_count; ++i) {
    candidates[i].map_valid = false;
    candidates[i].actors_clear = false;
  }
}

bool player_spawn_validate_candidates(
    Wram *wram, const PlayerRuntimeRegistry *registry,
    PlayerSpawnCandidate *candidates, size_t candidate_count,
    uint32_t candidate_radius, uint32_t obstacle_radius,
    PlayerSpawnCandidateValidationStats *stats) {
  if (stats == NULL || (candidate_count != 0u && candidates == NULL)) {
    invalidate_candidates(candidates, candidate_count);
    return false;
  }

  memset(stats, 0, sizeof *stats);
  stats->candidate_count = candidate_count;
  invalidate_candidates(candidates, candidate_count);

  if (wram == NULL || registry == NULL) return false;
  if (candidate_count == 0u) return true;

  PlayerSpawnObstacle obstacles[PLAYER_SPAWN_ACTOR_CAPACITY];
  if (!player_spawn_actor_snapshot_build(
          wram, registry, obstacle_radius, obstacles,
          &stats->actor_snapshot))
    return false;

  for (size_t i = 0; i < candidate_count; ++i) {
    PlayerSpawnCandidate *candidate = &candidates[i];
    PlayerSpawnTerrainValidation terrain;
    if (player_spawn_validate_terrain(
            wram, candidate->x, candidate->y, &terrain) !=
            PLAYER_SPAWN_TERRAIN_OK ||
        !terrain.map_valid) {
      ++stats->terrain_rejected_count;
      continue;
    }

    candidate->map_valid = true;
    ++stats->map_valid_count;

    PlayerSpawnClearance clearance;
    if (player_spawn_check_dynamic_clearance(
            candidate->x, candidate->y, candidate_radius,
            obstacles, stats->actor_snapshot.obstacle_count,
            &clearance) != PLAYER_SPAWN_CLEARANCE_OK)
      return false;

    candidate->actors_clear = clearance.clear;
    if (clearance.clear)
      ++stats->actor_clear_count;
    else
      ++stats->actor_blocked_count;
  }
  return true;
}
