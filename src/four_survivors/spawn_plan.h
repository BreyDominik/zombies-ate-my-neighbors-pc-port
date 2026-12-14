#ifndef ZAMN_FOUR_SURVIVORS_SPAWN_PLAN_H
#define ZAMN_FOUR_SURVIVORS_SPAWN_PLAN_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  int32_t x;
  int32_t y;
  bool map_valid;
  bool actors_clear;
  bool hazard_free;
} PlayerSpawnCandidate;

typedef struct {
  int32_t x;
  int32_t y;
  bool occupied;
} PlayerSpawnOccupant;

typedef struct {
  size_t p3_candidate_index;
  size_t p4_candidate_index;
  uint64_t minimum_distance_squared;
  bool found;
} PlayerSpawnPlan;

/*
 * Choose distinct, prevalidated positions for supplemental P3/P4.
 * Existing occupants (normally original P1/P2) are never moved.
 * A candidate is eligible only when map_valid, actors_clear and hazard_free are all true.
 * The selected pair maximizes its minimum squared distance to every existing
 * occupant and to each other, subject to minimum_separation_sq.
 * Equal-scoring pairs resolve by ascending candidate indices.
 *
 * This planner does not inspect map data or decide whether a point is safe;
 * the caller must obtain and validate candidates from the actual level.
 */
PlayerSpawnPlan player_spawn_plan_supplemental(
    const PlayerSpawnOccupant *occupants, size_t occupant_count,
    const PlayerSpawnCandidate *candidates, size_t candidate_count,
    uint64_t minimum_separation_sq);

#ifdef __cplusplus
}
#endif

#endif
