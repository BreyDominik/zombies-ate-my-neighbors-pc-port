#include "target_select.h"

#include <stdio.h>

#define CHECK(condition) do { \
  if (!(condition)) { \
    fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #condition); \
    return false; \
  } \
} while (0)

static void setup(PlayerTargetCandidate c[PLAYER_MANAGER_CAPACITY]) {
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    c[i].id = (PlayerId)i;
    c[i].x = 0;
    c[i].y = 0;
    c[i].active = false;
    c[i].alive = false;
    c[i].targetable = false;
  }
}

static bool selects_nearest_eligible_player(void) {
  PlayerTargetCandidate c[PLAYER_MANAGER_CAPACITY];
  setup(c);
  c[0] = (PlayerTargetCandidate){PLAYER_ID_P1, 30, 0, true, true, true};
  c[2] = (PlayerTargetCandidate){PLAYER_ID_P3, 4, 0, true, true, true};
  PlayerTargetResult r = player_target_select(0, 0, c, PLAYER_TARGET_NONE, 0);
  CHECK(r.found && r.target == PLAYER_ID_P3 && r.distance_squared == 16);
  return true;
}

static bool excludes_inactive_dead_and_untargetable_players(void) {
  PlayerTargetCandidate c[PLAYER_MANAGER_CAPACITY];
  setup(c);
  c[0] = (PlayerTargetCandidate){PLAYER_ID_P1, 1, 0, false, true, true};
  c[1] = (PlayerTargetCandidate){PLAYER_ID_P2, 2, 0, true, false, true};
  c[2] = (PlayerTargetCandidate){PLAYER_ID_P3, 3, 0, true, true, false};
  c[3] = (PlayerTargetCandidate){PLAYER_ID_P4, 4, 0, true, true, true};
  PlayerTargetResult r = player_target_select(0, 0, c, PLAYER_TARGET_NONE, 0);
  CHECK(r.found && r.target == PLAYER_ID_P4);
  return true;
}

static bool stable_tie_break_prefers_lowest_player_id(void) {
  PlayerTargetCandidate c[PLAYER_MANAGER_CAPACITY];
  setup(c);
  c[1] = (PlayerTargetCandidate){PLAYER_ID_P2, 5, 0, true, true, true};
  c[3] = (PlayerTargetCandidate){PLAYER_ID_P4, -5, 0, true, true, true};
  PlayerTargetResult r = player_target_select(0, 0, c, PLAYER_TARGET_NONE, 0);
  CHECK(r.found && r.target == PLAYER_ID_P2);
  return true;
}

static bool hysteresis_retains_current_target_within_margin(void) {
  PlayerTargetCandidate c[PLAYER_MANAGER_CAPACITY];
  setup(c);
  c[0] = (PlayerTargetCandidate){PLAYER_ID_P1, 10, 0, true, true, true};
  c[1] = (PlayerTargetCandidate){PLAYER_ID_P2, 9, 0, true, true, true};
  PlayerTargetResult r = player_target_select(0, 0, c, PLAYER_ID_P1, 20);
  CHECK(r.found && r.target == PLAYER_ID_P1 && r.distance_squared == 100);
  return true;
}

static bool switches_when_challenger_exceeds_margin(void) {
  PlayerTargetCandidate c[PLAYER_MANAGER_CAPACITY];
  setup(c);
  c[0] = (PlayerTargetCandidate){PLAYER_ID_P1, 20, 0, true, true, true};
  c[1] = (PlayerTargetCandidate){PLAYER_ID_P2, 2, 0, true, true, true};
  PlayerTargetResult r = player_target_select(0, 0, c, PLAYER_ID_P1, 10);
  CHECK(r.found && r.target == PLAYER_ID_P2 && r.distance_squared == 4);
  return true;
}

static bool falls_back_when_current_target_becomes_ineligible(void) {
  PlayerTargetCandidate c[PLAYER_MANAGER_CAPACITY];
  setup(c);
  c[0] = (PlayerTargetCandidate){PLAYER_ID_P1, 1, 0, true, false, true};
  c[2] = (PlayerTargetCandidate){PLAYER_ID_P3, 3, 0, true, true, true};
  PlayerTargetResult r = player_target_select(0, 0, c, PLAYER_ID_P1, UINT64_MAX);
  CHECK(r.found && r.target == PLAYER_ID_P3);
  return true;
}

static bool handles_empty_and_null_candidate_sets(void) {
  PlayerTargetCandidate c[PLAYER_MANAGER_CAPACITY];
  setup(c);
  PlayerTargetResult empty = player_target_select(0, 0, c, PLAYER_TARGET_NONE, 0);
  PlayerTargetResult null_set =
      player_target_select(0, 0, NULL, PLAYER_TARGET_NONE, 0);
  CHECK(!empty.found && empty.target == PLAYER_TARGET_NONE);
  CHECK(!null_set.found && null_set.target == PLAYER_TARGET_NONE);
  return true;
}

static bool saturates_extreme_coordinate_distance(void) {
  PlayerTargetCandidate c[PLAYER_MANAGER_CAPACITY];
  setup(c);
  c[0] = (PlayerTargetCandidate){PLAYER_ID_P1, INT32_MIN, INT32_MIN,
                                  true, true, true};
  PlayerTargetResult r =
      player_target_select(INT32_MAX, INT32_MAX, c, PLAYER_TARGET_NONE, 0);
  CHECK(r.found && r.target == PLAYER_ID_P1 &&
        r.distance_squared == UINT64_MAX);
  return true;
}

int main(void) {
  const struct { const char *name; bool (*run)(void); } tests[] = {
      {"selects_nearest_eligible_player", selects_nearest_eligible_player},
      {"excludes_inactive_dead_and_untargetable_players", excludes_inactive_dead_and_untargetable_players},
      {"stable_tie_break_prefers_lowest_player_id", stable_tie_break_prefers_lowest_player_id},
      {"hysteresis_retains_current_target_within_margin", hysteresis_retains_current_target_within_margin},
      {"switches_when_challenger_exceeds_margin", switches_when_challenger_exceeds_margin},
      {"falls_back_when_current_target_becomes_ineligible", falls_back_when_current_target_becomes_ineligible},
      {"handles_empty_and_null_candidate_sets", handles_empty_and_null_candidate_sets},
      {"saturates_extreme_coordinate_distance", saturates_extreme_coordinate_distance},
  };
  unsigned passed = 0;
  for (size_t i = 0; i < sizeof tests / sizeof tests[0]; ++i) {
    if (!tests[i].run()) {
      fprintf(stderr, "FAILED: %s\n", tests[i].name);
      return 1;
    }
    ++passed;
  }
  printf("target selection: %u/%zu tests passed\n", passed,
         sizeof tests / sizeof tests[0]);
  return 0;
}
