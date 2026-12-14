#ifndef ZAMN_FOUR_SURVIVORS_SPAWN_CANDIDATE_VALIDATION_H
#define ZAMN_FOUR_SURVIVORS_SPAWN_CANDIDATE_VALIDATION_H

#include "spawn_actor_snapshot.h"
#include "spawn_plan.h"
#include "spawn_terrain.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  size_t candidate_count;
  size_t map_valid_count;
  size_t actor_clear_count;
  size_t terrain_rejected_count;
  size_t actor_blocked_count;
  PlayerSpawnActorSnapshotStats actor_snapshot;
} PlayerSpawnCandidateValidationStats;

/*
 * Validate candidate terrain and active collidable actor clearance against one
 * snapshot of all 32 actor slots. map_valid and actors_clear are overwritten;
 * hazard_free is preserved for a separate caller-owned scripted-hazard check.
 * Coordinates and radii use the same world-space pixel units.
 */
bool player_spawn_validate_candidates(
    Wram *wram, const PlayerRuntimeRegistry *registry,
    PlayerSpawnCandidate *candidates, size_t candidate_count,
    uint32_t candidate_radius, uint32_t obstacle_radius,
    PlayerSpawnCandidateValidationStats *stats);

#ifdef __cplusplus
}
#endif

#endif
