#include "spawn_clearance.h"

#include <stdio.h>

#define CHECK(condition) do { \
  if (!(condition)) { \
    fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #condition); \
    return false; \
  } \
} while (0)

static bool ignores_inactive_and_nonblocking_actors(void) {
  const PlayerSpawnObstacle obstacles[] = {
      {100, 100, 20, false, true},
      {100, 100, 20, true, false}};
  PlayerSpawnClearance result;
  CHECK(player_spawn_check_dynamic_clearance(
            100, 100, 10, obstacles, 2, &result) ==
        PLAYER_SPAWN_CLEARANCE_OK);
  CHECK(result.clear && result.checked_obstacles == 0u &&
        result.blocking_obstacles == 0u &&
        result.nearest_distance_squared == UINT64_MAX);
  return true;
}

static bool blocks_overlap_using_combined_radii(void) {
  const PlayerSpawnObstacle obstacle = {110, 100, 5, true, true};
  PlayerSpawnClearance result;
  CHECK(player_spawn_check_dynamic_clearance(
            100, 100, 6, &obstacle, 1, &result) ==
        PLAYER_SPAWN_CLEARANCE_OK);
  CHECK(!result.clear && result.checked_obstacles == 1u &&
        result.blocking_obstacles == 1u &&
        result.nearest_distance_squared == 100u);
  return true;
}

static bool touching_combined_radius_is_blocked(void) {
  const PlayerSpawnObstacle obstacle = {111, 100, 5, true, true};
  PlayerSpawnClearance result;
  CHECK(player_spawn_check_dynamic_clearance(
            100, 100, 6, &obstacle, 1, &result) ==
        PLAYER_SPAWN_CLEARANCE_OK);
  CHECK(!result.clear && result.blocking_obstacles == 1u);
  return true;
}

static bool permits_candidates_outside_all_clearance_radii(void) {
  const PlayerSpawnObstacle obstacles[] = {
      {100, 100, 4, true, true},
      {300, 300, 8, true, true}};
  PlayerSpawnClearance result;
  CHECK(player_spawn_check_dynamic_clearance(
            200, 200, 12, obstacles, 2, &result) ==
        PLAYER_SPAWN_CLEARANCE_OK);
  CHECK(result.clear && result.checked_obstacles == 2u &&
        result.blocking_obstacles == 0u &&
        result.nearest_distance_squared == 20000u);
  return true;
}

static bool handles_negative_world_coordinates(void) {
  const PlayerSpawnObstacle obstacle = {-105, -100, 3, true, true};
  PlayerSpawnClearance result;
  CHECK(player_spawn_check_dynamic_clearance(
            -100, -100, 2, &obstacle, 1, &result) ==
        PLAYER_SPAWN_CLEARANCE_OK);
  CHECK(!result.clear && result.nearest_distance_squared == 25u);
  return true;
}

static bool saturates_extreme_distance_and_radius_arithmetic(void) {
  const PlayerSpawnObstacle far = {INT32_MAX, INT32_MAX, 0, true, true};
  PlayerSpawnClearance result;
  CHECK(player_spawn_check_dynamic_clearance(
            INT32_MIN, INT32_MIN, 0, &far, 1, &result) ==
        PLAYER_SPAWN_CLEARANCE_OK);
  CHECK(result.clear && result.nearest_distance_squared != 0u);
  const PlayerSpawnObstacle near = {INT32_MIN, INT32_MIN, UINT32_MAX,
                                     true, true};
  CHECK(player_spawn_check_dynamic_clearance(
            INT32_MIN, INT32_MIN, UINT32_MAX, &near, 1, &result) ==
        PLAYER_SPAWN_CLEARANCE_OK);
  CHECK(!result.clear);
  return true;
}

static bool candidate_adapter_fails_closed_and_preserves_map_validity(void) {
  PlayerSpawnCandidate candidate = {100, 100, true, true, true};
  const PlayerSpawnObstacle obstacle = {104, 100, 2, true, true};
  PlayerSpawnClearance result;
  CHECK(player_spawn_candidate_set_dynamic_safety(
            &candidate, 3, &obstacle, 1, &result) ==
        PLAYER_SPAWN_CLEARANCE_OK);
  CHECK(!candidate.actors_clear && candidate.hazard_free && candidate.map_valid && !result.clear);
  CHECK(player_spawn_candidate_set_dynamic_safety(
            &candidate, 3, NULL, 0, &result) ==
        PLAYER_SPAWN_CLEARANCE_OK);
  CHECK(candidate.actors_clear && candidate.hazard_free && candidate.map_valid && result.clear);
  CHECK(player_spawn_candidate_set_dynamic_safety(
            &candidate, 3, NULL, 1, &result) ==
        PLAYER_SPAWN_CLEARANCE_ERROR_NULL_ARGUMENT);
  CHECK(!candidate.actors_clear && candidate.hazard_free);
  return true;
}

static bool rejects_null_arguments(void) {
  PlayerSpawnClearance result;
  const PlayerSpawnObstacle obstacle = {0, 0, 1, true, true};
  CHECK(player_spawn_check_dynamic_clearance(
            0, 0, 1, NULL, 1, &result) ==
        PLAYER_SPAWN_CLEARANCE_ERROR_NULL_ARGUMENT);
  CHECK(player_spawn_check_dynamic_clearance(
            0, 0, 1, NULL, 0, NULL) ==
        PLAYER_SPAWN_CLEARANCE_ERROR_NULL_ARGUMENT);
  CHECK(player_spawn_candidate_set_dynamic_safety(
            NULL, 1, &obstacle, 1, &result) ==
        PLAYER_SPAWN_CLEARANCE_ERROR_NULL_ARGUMENT);
  return true;
}

int main(void) {
  const struct { const char *name; bool (*run)(void); } tests[] = {
      {"ignores_inactive_and_nonblocking_actors", ignores_inactive_and_nonblocking_actors},
      {"blocks_overlap_using_combined_radii", blocks_overlap_using_combined_radii},
      {"touching_combined_radius_is_blocked", touching_combined_radius_is_blocked},
      {"permits_candidates_outside_all_clearance_radii", permits_candidates_outside_all_clearance_radii},
      {"handles_negative_world_coordinates", handles_negative_world_coordinates},
      {"saturates_extreme_distance_and_radius_arithmetic", saturates_extreme_distance_and_radius_arithmetic},
      {"candidate_adapter_fails_closed_and_preserves_map_validity", candidate_adapter_fails_closed_and_preserves_map_validity},
      {"rejects_null_arguments", rejects_null_arguments},
  };
  unsigned passed = 0;
  for (size_t i = 0; i < sizeof tests / sizeof tests[0]; ++i) {
    if (!tests[i].run()) {
      fprintf(stderr, "FAILED: %s\n", tests[i].name);
      return 1;
    }
    ++passed;
  }
  printf("spawn dynamic clearance: %u/%zu tests passed\n", passed,
         sizeof tests / sizeof tests[0]);
  return 0;
}
