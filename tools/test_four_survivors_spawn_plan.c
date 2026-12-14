#include "spawn_plan.h"

#include <stdio.h>

#define CHECK(condition) do { \
  if (!(condition)) { \
    fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #condition); \
    return false; \
  } \
} while (0)

static bool preserves_original_player_positions(void) {
  const PlayerSpawnOccupant occupants[] = {
      {0, 0, true}, {100, 0, true}};
  const PlayerSpawnCandidate candidates[] = {
      {-100, 0, true, true, true}, {200, 0, true, true, true},
      {10, 0, true, true, true}, {90, 0, true, true, true}};
  PlayerSpawnPlan plan = player_spawn_plan_supplemental(
      occupants, 2, candidates, 4, 100);
  CHECK(plan.found);
  CHECK(plan.p3_candidate_index == 0 && plan.p4_candidate_index == 1);
  CHECK(plan.minimum_distance_squared == 10000);
  return true;
}

static bool rejects_unvalidated_or_hazardous_candidates(void) {
  const PlayerSpawnCandidate candidates[] = {
      {0, 0, false, true, true}, {10, 0, true, true, false},
      {20, 0, true, true, true}, {30, 0, true, true, true}};
  PlayerSpawnPlan plan =
      player_spawn_plan_supplemental(NULL, 0, candidates, 4, 1);
  CHECK(plan.found && plan.p3_candidate_index == 2 &&
        plan.p4_candidate_index == 3);
  return true;
}

static bool enforces_minimum_pair_separation(void) {
  const PlayerSpawnCandidate candidates[] = {
      {0, 0, true, true, true}, {5, 0, true, true, true}, {20, 0, true, true, true}};
  PlayerSpawnPlan plan =
      player_spawn_plan_supplemental(NULL, 0, candidates, 3, 100);
  CHECK(plan.found && plan.p3_candidate_index == 0 &&
        plan.p4_candidate_index == 2);
  return true;
}

static bool maximizes_minimum_clearance_from_existing_players(void) {
  const PlayerSpawnOccupant occupants[] = {{0, 0, true}};
  const PlayerSpawnCandidate candidates[] = {
      {2, 0, true, true, true}, {3, 0, true, true, true},
      {20, 0, true, true, true}, {30, 0, true, true, true}};
  PlayerSpawnPlan plan =
      player_spawn_plan_supplemental(occupants, 1, candidates, 4, 1);
  CHECK(plan.found && plan.p3_candidate_index == 2 &&
        plan.p4_candidate_index == 3);
  CHECK(plan.minimum_distance_squared == 100);
  return true;
}

static bool deterministic_tie_break_uses_candidate_order(void) {
  const PlayerSpawnCandidate candidates[] = {
      {-10, 0, true, true, true}, {10, 0, true, true, true},
      {0, -10, true, true, true}, {0, 10, true, true, true}};
  PlayerSpawnPlan plan =
      player_spawn_plan_supplemental(NULL, 0, candidates, 4, 1);
  CHECK(plan.found && plan.p3_candidate_index == 0 &&
        plan.p4_candidate_index == 1);
  return true;
}

static bool rejects_when_no_safe_pair_exists(void) {
  const PlayerSpawnCandidate candidates[] = {
      {0, 0, true, true, true}, {1, 0, true, true, true},
      {2, 0, true, true, false}, {3, 0, true, false, true}};
  PlayerSpawnPlan plan =
      player_spawn_plan_supplemental(NULL, 0, candidates, 4, 100);
  CHECK(!plan.found);
  return true;
}

static bool ignores_unoccupied_slots(void) {
  const PlayerSpawnOccupant occupants[] = {
      {0, 0, false}, {100, 0, false}};
  const PlayerSpawnCandidate candidates[] = {
      {0, 0, true, true, true}, {10, 0, true, true, true}};
  PlayerSpawnPlan plan =
      player_spawn_plan_supplemental(occupants, 2, candidates, 2, 100);
  CHECK(plan.found && plan.minimum_distance_squared == 100);
  return true;
}

static bool never_overlaps_an_existing_player_even_with_zero_threshold(void) {
  const PlayerSpawnOccupant occupants[] = {{0, 0, true}};
  const PlayerSpawnCandidate candidates[] = {
      {0, 0, true, true, true}, {10, 0, true, true, true}};
  PlayerSpawnPlan plan =
      player_spawn_plan_supplemental(occupants, 1, candidates, 2, 0);
  CHECK(!plan.found);
  return true;
}

static bool rejects_candidates_with_uncleared_dynamic_actors(void) {
  const PlayerSpawnCandidate candidates[] = {
      {0, 0, true, false, true}, {100, 0, true, true, true},
      {200, 0, true, true, true}};
  PlayerSpawnPlan plan =
      player_spawn_plan_supplemental(NULL, 0, candidates, 3, 1);
  CHECK(plan.found && plan.p3_candidate_index == 1 &&
        plan.p4_candidate_index == 2);
  return true;
}

static bool rejects_invalid_arguments(void) {
  const PlayerSpawnCandidate candidates[] = {
      {0, 0, true, true, true}, {10, 0, true, true, true}};
  CHECK(!player_spawn_plan_supplemental(NULL, 0, NULL, 2, 1).found);
  CHECK(!player_spawn_plan_supplemental(NULL, 0, candidates, 1, 1).found);
  CHECK(!player_spawn_plan_supplemental(NULL, 1, candidates, 2, 1).found);
  return true;
}

int main(void) {
  const struct { const char *name; bool (*run)(void); } tests[] = {
      {"preserves_original_player_positions", preserves_original_player_positions},
      {"rejects_unvalidated_or_hazardous_candidates", rejects_unvalidated_or_hazardous_candidates},
      {"enforces_minimum_pair_separation", enforces_minimum_pair_separation},
      {"maximizes_minimum_clearance_from_existing_players", maximizes_minimum_clearance_from_existing_players},
      {"deterministic_tie_break_uses_candidate_order", deterministic_tie_break_uses_candidate_order},
      {"rejects_when_no_safe_pair_exists", rejects_when_no_safe_pair_exists},
      {"rejects_candidates_with_uncleared_dynamic_actors", rejects_candidates_with_uncleared_dynamic_actors},
      {"ignores_unoccupied_slots", ignores_unoccupied_slots},
      {"never_overlaps_an_existing_player_even_with_zero_threshold", never_overlaps_an_existing_player_even_with_zero_threshold},
      {"rejects_invalid_arguments", rejects_invalid_arguments},
  };
  unsigned passed = 0;
  for (size_t i = 0; i < sizeof tests / sizeof tests[0]; ++i) {
    if (!tests[i].run()) {
      fprintf(stderr, "FAILED: %s\n", tests[i].name);
      return 1;
    }
    ++passed;
  }
  printf("spawn planning: %u/%zu tests passed\n", passed,
         sizeof tests / sizeof tests[0]);
  return 0;
}
