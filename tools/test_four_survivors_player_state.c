#include "player_state.h"

#include <inttypes.h>
#include <stdio.h>

typedef bool (*TestFunction)(void);

typedef struct {
  const char *name;
  TestFunction function;
} TestCase;

#define CHECK(condition)                                                       \
  do {                                                                         \
    if (!(condition)) {                                                        \
      fprintf(stderr, "    assertion failed: %s (%s:%d)\n", #condition,       \
              __FILE__, __LINE__);                                             \
      return false;                                                            \
    }                                                                          \
  } while (0)

static bool test_store_initialization_is_empty(void) {
  PlayerStateStore store;
  size_t i;

  player_state_store_init(&store);
  for (i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    CHECK(store.slots[i].initialized == false);
    CHECK(store.slots[i].score == 0u);
    CHECK(store.slots[i].lives == 0u);
  }
  return true;
}

static bool test_initialize_all_four_players(void) {
  PlayerStateStore store;
  size_t i;

  player_state_store_init(&store);
  for (i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    CHECK(player_state_initialize(&store, (PlayerId)i, 0u, 3u) ==
          PLAYER_STATE_OK);
  }
  for (i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    const PlayerState *state = player_state_get(&store, (PlayerId)i);
    CHECK(state != NULL);
    CHECK(state->lives == 3u);
  }
  return true;
}

static bool test_initial_values_are_caller_defined(void) {
  PlayerStateStore store;
  const PlayerState *state;

  player_state_store_init(&store);
  CHECK(player_state_initialize(&store, PLAYER_ID_P2, 1250u, 7u) ==
        PLAYER_STATE_OK);
  state = player_state_get(&store, PLAYER_ID_P2);
  CHECK(state != NULL);
  CHECK(state->score == 1250u);
  CHECK(state->lives == 7u);
  return true;
}

static bool test_duplicate_initialization_is_rejected(void) {
  PlayerStateStore store;

  player_state_store_init(&store);
  CHECK(player_state_initialize(&store, PLAYER_ID_P1, 0u, 2u) ==
        PLAYER_STATE_OK);
  CHECK(player_state_initialize(&store, PLAYER_ID_P1, 0u, 2u) ==
        PLAYER_STATE_ERROR_ALREADY_INITIALIZED);
  return true;
}

static bool test_score_is_individual(void) {
  PlayerStateStore store;
  const PlayerState *p1;
  const PlayerState *p2;
  const PlayerState *p3;
  const PlayerState *p4;

  player_state_store_init(&store);
  CHECK(player_state_initialize(&store, PLAYER_ID_P1, 10u, 2u) == PLAYER_STATE_OK);
  CHECK(player_state_initialize(&store, PLAYER_ID_P2, 20u, 2u) == PLAYER_STATE_OK);
  CHECK(player_state_initialize(&store, PLAYER_ID_P3, 30u, 2u) == PLAYER_STATE_OK);
  CHECK(player_state_initialize(&store, PLAYER_ID_P4, 40u, 2u) == PLAYER_STATE_OK);
  CHECK(player_state_add_score(&store, PLAYER_ID_P3, 500u) == PLAYER_STATE_OK);

  p1 = player_state_get(&store, PLAYER_ID_P1);
  p2 = player_state_get(&store, PLAYER_ID_P2);
  p3 = player_state_get(&store, PLAYER_ID_P3);
  p4 = player_state_get(&store, PLAYER_ID_P4);
  CHECK(p1 != NULL && p1->score == 10u);
  CHECK(p2 != NULL && p2->score == 20u);
  CHECK(p3 != NULL && p3->score == 530u);
  CHECK(p4 != NULL && p4->score == 40u);
  return true;
}

static bool test_lives_are_individual(void) {
  PlayerStateStore store;
  const PlayerState *p1;
  const PlayerState *p2;
  const PlayerState *p3;
  const PlayerState *p4;

  player_state_store_init(&store);
  CHECK(player_state_initialize(&store, PLAYER_ID_P1, 0u, 2u) == PLAYER_STATE_OK);
  CHECK(player_state_initialize(&store, PLAYER_ID_P2, 0u, 3u) == PLAYER_STATE_OK);
  CHECK(player_state_initialize(&store, PLAYER_ID_P3, 0u, 4u) == PLAYER_STATE_OK);
  CHECK(player_state_initialize(&store, PLAYER_ID_P4, 0u, 5u) == PLAYER_STATE_OK);
  CHECK(player_state_lose_life(&store, PLAYER_ID_P2) == PLAYER_STATE_OK);

  p1 = player_state_get(&store, PLAYER_ID_P1);
  p2 = player_state_get(&store, PLAYER_ID_P2);
  p3 = player_state_get(&store, PLAYER_ID_P3);
  p4 = player_state_get(&store, PLAYER_ID_P4);
  CHECK(p1 != NULL && p1->lives == 2u);
  CHECK(p2 != NULL && p2->lives == 2u);
  CHECK(p3 != NULL && p3->lives == 4u);
  CHECK(p4 != NULL && p4->lives == 5u);
  return true;
}

static bool test_score_overflow_is_rejected_without_mutation(void) {
  PlayerStateStore store;
  const PlayerState *state;

  player_state_store_init(&store);
  CHECK(player_state_initialize(&store, PLAYER_ID_P1, UINT64_MAX - 1u, 1u) ==
        PLAYER_STATE_OK);
  CHECK(player_state_add_score(&store, PLAYER_ID_P1, 2u) ==
        PLAYER_STATE_ERROR_SCORE_OVERFLOW);
  state = player_state_get(&store, PLAYER_ID_P1);
  CHECK(state != NULL && state->score == UINT64_MAX - 1u);
  return true;
}

static bool test_lives_overflow_is_rejected_without_mutation(void) {
  PlayerStateStore store;
  const PlayerState *state;

  player_state_store_init(&store);
  CHECK(player_state_initialize(&store, PLAYER_ID_P1, 0u, UINT32_MAX) ==
        PLAYER_STATE_OK);
  CHECK(player_state_gain_lives(&store, PLAYER_ID_P1, 1u) ==
        PLAYER_STATE_ERROR_LIVES_OVERFLOW);
  state = player_state_get(&store, PLAYER_ID_P1);
  CHECK(state != NULL && state->lives == UINT32_MAX);
  return true;
}

static bool test_cannot_lose_life_below_zero(void) {
  PlayerStateStore store;

  player_state_store_init(&store);
  CHECK(player_state_initialize(&store, PLAYER_ID_P1, 0u, 0u) == PLAYER_STATE_OK);
  CHECK(player_state_lose_life(&store, PLAYER_ID_P1) ==
        PLAYER_STATE_ERROR_NO_LIVES);
  return true;
}

static bool test_setters_replace_only_target_value(void) {
  PlayerStateStore store;
  const PlayerState *p1;
  const PlayerState *p2;

  player_state_store_init(&store);
  CHECK(player_state_initialize(&store, PLAYER_ID_P1, 1u, 2u) == PLAYER_STATE_OK);
  CHECK(player_state_initialize(&store, PLAYER_ID_P2, 3u, 4u) == PLAYER_STATE_OK);
  CHECK(player_state_set_score(&store, PLAYER_ID_P2, 99u) == PLAYER_STATE_OK);
  CHECK(player_state_set_lives(&store, PLAYER_ID_P2, 8u) == PLAYER_STATE_OK);

  p1 = player_state_get(&store, PLAYER_ID_P1);
  p2 = player_state_get(&store, PLAYER_ID_P2);
  CHECK(p1 != NULL && p1->score == 1u && p1->lives == 2u);
  CHECK(p2 != NULL && p2->score == 99u && p2->lives == 8u);
  return true;
}

static bool test_clear_removes_only_target_state(void) {
  PlayerStateStore store;

  player_state_store_init(&store);
  CHECK(player_state_initialize(&store, PLAYER_ID_P1, 100u, 2u) == PLAYER_STATE_OK);
  CHECK(player_state_initialize(&store, PLAYER_ID_P2, 200u, 3u) == PLAYER_STATE_OK);
  CHECK(player_state_clear(&store, PLAYER_ID_P1) == PLAYER_STATE_OK);
  CHECK(player_state_get(&store, PLAYER_ID_P1) == NULL);
  CHECK(player_state_get(&store, PLAYER_ID_P2) != NULL);
  return true;
}

static bool test_uninitialized_state_is_not_mutable(void) {
  PlayerStateStore store;

  player_state_store_init(&store);
  CHECK(player_state_add_score(&store, PLAYER_ID_P1, 1u) ==
        PLAYER_STATE_ERROR_NOT_INITIALIZED);
  CHECK(player_state_lose_life(&store, PLAYER_ID_P1) ==
        PLAYER_STATE_ERROR_NOT_INITIALIZED);
  return true;
}

static bool test_invalid_ids_and_null_arguments(void) {
  PlayerStateStore store;

  player_state_store_init(&store);
  CHECK(player_state_initialize(NULL, PLAYER_ID_P1, 0u, 0u) ==
        PLAYER_STATE_ERROR_NULL_ARGUMENT);
  CHECK(player_state_initialize(&store, (PlayerId)-1, 0u, 0u) ==
        PLAYER_STATE_ERROR_INVALID_ID);
  CHECK(player_state_get(NULL, PLAYER_ID_P1) == NULL);
  CHECK(player_state_get(&store, (PlayerId)4) == NULL);
  CHECK(player_state_set_score(NULL, PLAYER_ID_P1, 1u) ==
        PLAYER_STATE_ERROR_NULL_ARGUMENT);
  return true;
}

static bool test_stores_are_independent(void) {
  PlayerStateStore first;
  PlayerStateStore second;
  const PlayerState *state;

  player_state_store_init(&first);
  player_state_store_init(&second);
  CHECK(player_state_initialize(&first, PLAYER_ID_P4, 10u, 1u) == PLAYER_STATE_OK);
  CHECK(player_state_initialize(&second, PLAYER_ID_P4, 90u, 9u) == PLAYER_STATE_OK);
  CHECK(player_state_add_score(&first, PLAYER_ID_P4, 5u) == PLAYER_STATE_OK);

  state = player_state_get(&first, PLAYER_ID_P4);
  CHECK(state != NULL && state->score == 15u);
  state = player_state_get(&second, PLAYER_ID_P4);
  CHECK(state != NULL && state->score == 90u && state->lives == 9u);
  return true;
}

static bool test_zero_increment_is_safe(void) {
  PlayerStateStore store;
  const PlayerState *state;

  player_state_store_init(&store);
  CHECK(player_state_initialize(&store, PLAYER_ID_P1, 42u, 2u) == PLAYER_STATE_OK);
  CHECK(player_state_add_score(&store, PLAYER_ID_P1, 0u) == PLAYER_STATE_OK);
  CHECK(player_state_gain_lives(&store, PLAYER_ID_P1, 0u) == PLAYER_STATE_OK);
  state = player_state_get(&store, PLAYER_ID_P1);
  CHECK(state != NULL && state->score == 42u && state->lives == 2u);
  return true;
}

int main(void) {
  static const TestCase tests[] = {
      {"store_initialization_is_empty", test_store_initialization_is_empty},
      {"initialize_all_four_players", test_initialize_all_four_players},
      {"initial_values_are_caller_defined", test_initial_values_are_caller_defined},
      {"duplicate_initialization_is_rejected", test_duplicate_initialization_is_rejected},
      {"score_is_individual", test_score_is_individual},
      {"lives_are_individual", test_lives_are_individual},
      {"score_overflow_is_rejected_without_mutation", test_score_overflow_is_rejected_without_mutation},
      {"lives_overflow_is_rejected_without_mutation", test_lives_overflow_is_rejected_without_mutation},
      {"cannot_lose_life_below_zero", test_cannot_lose_life_below_zero},
      {"setters_replace_only_target_value", test_setters_replace_only_target_value},
      {"clear_removes_only_target_state", test_clear_removes_only_target_state},
      {"uninitialized_state_is_not_mutable", test_uninitialized_state_is_not_mutable},
      {"invalid_ids_and_null_arguments", test_invalid_ids_and_null_arguments},
      {"stores_are_independent", test_stores_are_independent},
      {"zero_increment_is_safe", test_zero_increment_is_safe},
  };
  size_t i;
  size_t passed = 0u;

  for (i = 0; i < sizeof(tests) / sizeof(tests[0]); ++i) {
    if (tests[i].function()) {
      ++passed;
      printf("[PASS] %s\n", tests[i].name);
    } else {
      printf("[FAIL] %s\n", tests[i].name);
    }
  }

  printf("%zu/%zu tests passed.\n", passed,
         sizeof(tests) / sizeof(tests[0]));
  return passed == sizeof(tests) / sizeof(tests[0]) ? 0 : 1;
}
