#include "spawn_plan.h"

static uint64_t saturating_add(uint64_t a, uint64_t b) {
  return UINT64_MAX - a < b ? UINT64_MAX : a + b;
}

static uint64_t square_i64(int64_t value) {
  const uint64_t magnitude =
      value < 0 ? (uint64_t)(-value) : (uint64_t)value;
  if (magnitude != 0 && magnitude > UINT64_MAX / magnitude)
    return UINT64_MAX;
  return magnitude * magnitude;
}

static uint64_t distance_squared(int32_t ax, int32_t ay,
                                 int32_t bx, int32_t by) {
  return saturating_add(square_i64((int64_t)ax - bx),
                        square_i64((int64_t)ay - by));
}

static uint64_t candidate_clearance(
    const PlayerSpawnCandidate *candidate,
    const PlayerSpawnOccupant *occupants, size_t occupant_count) {
  uint64_t clearance = UINT64_MAX;
  for (size_t i = 0; i < occupant_count; ++i) {
    if (!occupants[i].occupied) continue;
    const uint64_t distance =
        distance_squared(candidate->x, candidate->y,
                         occupants[i].x, occupants[i].y);
    if (distance < clearance) clearance = distance;
  }
  return clearance;
}

PlayerSpawnPlan player_spawn_plan_supplemental(
    const PlayerSpawnOccupant *occupants, size_t occupant_count,
    const PlayerSpawnCandidate *candidates, size_t candidate_count,
    uint64_t minimum_separation_sq) {
  PlayerSpawnPlan result = {0u, 0u, 0u, false};
  uint64_t best_score = 0u;

  if (candidates == NULL || candidate_count < 2u ||
      (occupant_count != 0u && occupants == NULL))
    return result;

  for (size_t i = 0; i < candidate_count; ++i) {
    const PlayerSpawnCandidate *a = &candidates[i];
    if (!a->map_valid || !a->actors_clear || !a->hazard_free) continue;
    const uint64_t clearance_a =
        candidate_clearance(a, occupants, occupant_count);

    for (size_t j = i + 1u; j < candidate_count; ++j) {
      const PlayerSpawnCandidate *b = &candidates[j];
      if (!b->map_valid || !b->actors_clear || !b->hazard_free) continue;

      const uint64_t pair_distance =
          distance_squared(a->x, a->y, b->x, b->y);
      if (pair_distance == 0u || pair_distance < minimum_separation_sq) continue;

      const uint64_t clearance_b =
          candidate_clearance(b, occupants, occupant_count);
      if (clearance_a == 0u || clearance_b == 0u) continue;
      const uint64_t score_a =
          clearance_a < pair_distance ? clearance_a : pair_distance;
      const uint64_t score =
          clearance_b < score_a ? clearance_b : score_a;
      if (score < minimum_separation_sq) continue;

      if (!result.found || score > best_score) {
        result.p3_candidate_index = i;
        result.p4_candidate_index = j;
        result.minimum_distance_squared = score;
        result.found = true;
        best_score = score;
      }
    }
  }

  return result;
}
