#include "player_manager.h"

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

static bool test_initialization_is_empty(void) {
  PlayerManager manager;
  size_t i;

  player_manager_init(&manager);
  CHECK(player_manager_registered_count(&manager) == 0u);
  CHECK(player_manager_active_count(&manager) == 0u);

  for (i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    CHECK(manager.slots[i].id == (PlayerId)i);
    CHECK(manager.slots[i].registered == false);
    CHECK(manager.slots[i].state == PLAYER_LIFECYCLE_UNREGISTERED);
  }
  return true;
}

static bool test_register_each_player(void) {
  PlayerManager manager;
  size_t i;

  player_manager_init(&manager);
  for (i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    CHECK(player_manager_register(&manager, (PlayerId)i) == PLAYER_MANAGER_OK);
  }

  CHECK(player_manager_registered_count(&manager) == PLAYER_MANAGER_CAPACITY);
  CHECK(player_manager_active_count(&manager) == 0u);
  return true;
}

static bool test_registration_starts_ready(void) {
  PlayerManager manager;
  const Player *player;

  player_manager_init(&manager);
  CHECK(player_manager_register(&manager, PLAYER_ID_P3) == PLAYER_MANAGER_OK);
  player = player_manager_get(&manager, PLAYER_ID_P3);
  CHECK(player != NULL);
  CHECK(player->id == PLAYER_ID_P3);
  CHECK(player->state == PLAYER_LIFECYCLE_READY);
  return true;
}

static bool test_duplicate_registration_is_rejected(void) {
  PlayerManager manager;

  player_manager_init(&manager);
  CHECK(player_manager_register(&manager, PLAYER_ID_P1) == PLAYER_MANAGER_OK);
  CHECK(player_manager_register(&manager, PLAYER_ID_P1) ==
        PLAYER_MANAGER_ERROR_ALREADY_REGISTERED);
  CHECK(player_manager_registered_count(&manager) == 1u);
  return true;
}

static bool test_invalid_ids_are_rejected(void) {
  PlayerManager manager;

  player_manager_init(&manager);
  CHECK(player_manager_register(&manager, (PlayerId)-1) ==
        PLAYER_MANAGER_ERROR_INVALID_ID);
  CHECK(player_manager_register(&manager, (PlayerId)4) ==
        PLAYER_MANAGER_ERROR_INVALID_ID);
  CHECK(player_manager_registered_count(&manager) == 0u);
  return true;
}

static bool test_unregistered_player_is_not_visible(void) {
  PlayerManager manager;

  player_manager_init(&manager);
  CHECK(player_manager_get(&manager, PLAYER_ID_P2) == NULL);
  CHECK(player_manager_unregister(&manager, PLAYER_ID_P2) ==
        PLAYER_MANAGER_ERROR_NOT_REGISTERED);
  return true;
}

static bool test_activation_and_deactivation(void) {
  PlayerManager manager;
  const Player *player;

  player_manager_init(&manager);
  CHECK(player_manager_register(&manager, PLAYER_ID_P2) == PLAYER_MANAGER_OK);
  CHECK(player_manager_activate(&manager, PLAYER_ID_P2) == PLAYER_MANAGER_OK);
  CHECK(player_manager_active_count(&manager) == 1u);

  player = player_manager_get(&manager, PLAYER_ID_P2);
  CHECK(player != NULL);
  CHECK(player->state == PLAYER_LIFECYCLE_ACTIVE);

  CHECK(player_manager_deactivate(&manager, PLAYER_ID_P2) == PLAYER_MANAGER_OK);
  CHECK(player_manager_active_count(&manager) == 0u);
  player = player_manager_get(&manager, PLAYER_ID_P2);
  CHECK(player != NULL);
  CHECK(player->state == PLAYER_LIFECYCLE_READY);
  return true;
}

static bool test_invalid_lifecycle_transitions_are_rejected(void) {
  PlayerManager manager;

  player_manager_init(&manager);
  CHECK(player_manager_activate(&manager, PLAYER_ID_P4) ==
        PLAYER_MANAGER_ERROR_NOT_REGISTERED);
  CHECK(player_manager_deactivate(&manager, PLAYER_ID_P4) ==
        PLAYER_MANAGER_ERROR_NOT_REGISTERED);
  CHECK(player_manager_register(&manager, PLAYER_ID_P4) == PLAYER_MANAGER_OK);
  CHECK(player_manager_deactivate(&manager, PLAYER_ID_P4) ==
        PLAYER_MANAGER_ERROR_INVALID_STATE);
  CHECK(player_manager_activate(&manager, PLAYER_ID_P4) == PLAYER_MANAGER_OK);
  CHECK(player_manager_activate(&manager, PLAYER_ID_P4) ==
        PLAYER_MANAGER_ERROR_INVALID_STATE);
  return true;
}

static bool test_active_player_must_be_deactivated_before_unregister(void) {
  PlayerManager manager;

  player_manager_init(&manager);
  CHECK(player_manager_register(&manager, PLAYER_ID_P1) == PLAYER_MANAGER_OK);
  CHECK(player_manager_activate(&manager, PLAYER_ID_P1) == PLAYER_MANAGER_OK);
  CHECK(player_manager_unregister(&manager, PLAYER_ID_P1) ==
        PLAYER_MANAGER_ERROR_INVALID_STATE);
  CHECK(player_manager_get(&manager, PLAYER_ID_P1) != NULL);
  CHECK(player_manager_deactivate(&manager, PLAYER_ID_P1) == PLAYER_MANAGER_OK);
  CHECK(player_manager_unregister(&manager, PLAYER_ID_P1) == PLAYER_MANAGER_OK);
  CHECK(player_manager_get(&manager, PLAYER_ID_P1) == NULL);
  return true;
}

static bool test_unregister_does_not_change_other_players(void) {
  PlayerManager manager;

  player_manager_init(&manager);
  CHECK(player_manager_register(&manager, PLAYER_ID_P1) == PLAYER_MANAGER_OK);
  CHECK(player_manager_register(&manager, PLAYER_ID_P2) == PLAYER_MANAGER_OK);
  CHECK(player_manager_register(&manager, PLAYER_ID_P4) == PLAYER_MANAGER_OK);
  CHECK(player_manager_unregister(&manager, PLAYER_ID_P2) == PLAYER_MANAGER_OK);

  CHECK(player_manager_registered_count(&manager) == 2u);
  CHECK(player_manager_get(&manager, PLAYER_ID_P1) != NULL);
  CHECK(player_manager_get(&manager, PLAYER_ID_P2) == NULL);
  CHECK(player_manager_get(&manager, PLAYER_ID_P4) != NULL);
  return true;
}

static bool test_reregistration_starts_with_clean_state(void) {
  PlayerManager manager;
  const Player *player;

  player_manager_init(&manager);
  CHECK(player_manager_register(&manager, PLAYER_ID_P3) == PLAYER_MANAGER_OK);
  CHECK(player_manager_activate(&manager, PLAYER_ID_P3) == PLAYER_MANAGER_OK);
  CHECK(player_manager_deactivate(&manager, PLAYER_ID_P3) == PLAYER_MANAGER_OK);
  CHECK(player_manager_unregister(&manager, PLAYER_ID_P3) == PLAYER_MANAGER_OK);
  CHECK(player_manager_register(&manager, PLAYER_ID_P3) == PLAYER_MANAGER_OK);

  player = player_manager_get(&manager, PLAYER_ID_P3);
  CHECK(player != NULL);
  CHECK(player->state == PLAYER_LIFECYCLE_READY);
  return true;
}

static bool test_managers_are_independent(void) {
  PlayerManager first;
  PlayerManager second;

  player_manager_init(&first);
  player_manager_init(&second);
  CHECK(player_manager_register(&first, PLAYER_ID_P1) == PLAYER_MANAGER_OK);
  CHECK(player_manager_registered_count(&first) == 1u);
  CHECK(player_manager_registered_count(&second) == 0u);
  return true;
}

static bool test_null_arguments_are_safe(void) {
  CHECK(player_manager_register(NULL, PLAYER_ID_P1) ==
        PLAYER_MANAGER_ERROR_NULL_ARGUMENT);
  CHECK(player_manager_unregister(NULL, PLAYER_ID_P1) ==
        PLAYER_MANAGER_ERROR_NULL_ARGUMENT);
  CHECK(player_manager_activate(NULL, PLAYER_ID_P1) ==
        PLAYER_MANAGER_ERROR_NULL_ARGUMENT);
  CHECK(player_manager_deactivate(NULL, PLAYER_ID_P1) ==
        PLAYER_MANAGER_ERROR_NULL_ARGUMENT);
  CHECK(player_manager_get(NULL, PLAYER_ID_P1) == NULL);
  CHECK(player_manager_registered_count(NULL) == 0u);
  CHECK(player_manager_active_count(NULL) == 0u);
  player_manager_init(NULL);
  return true;
}

static bool test_repeated_registration_cycles(void) {
  PlayerManager manager;
  size_t i;

  player_manager_init(&manager);
  for (i = 0; i < 100u; ++i) {
    CHECK(player_manager_register(&manager, PLAYER_ID_P4) == PLAYER_MANAGER_OK);
    CHECK(player_manager_unregister(&manager, PLAYER_ID_P4) == PLAYER_MANAGER_OK);
  }
  CHECK(player_manager_registered_count(&manager) == 0u);
  return true;
}


static bool test_registered_ids_are_enumerated_in_stable_order(void) {
  PlayerManager manager;
  PlayerId ids[PLAYER_MANAGER_CAPACITY];
  size_t written;

  player_manager_init(&manager);
  CHECK(player_manager_register(&manager, PLAYER_ID_P4) == PLAYER_MANAGER_OK);
  CHECK(player_manager_register(&manager, PLAYER_ID_P2) == PLAYER_MANAGER_OK);
  CHECK(player_manager_register(&manager, PLAYER_ID_P1) == PLAYER_MANAGER_OK);

  written = player_manager_copy_registered_ids(&manager, ids,
                                               PLAYER_MANAGER_CAPACITY);
  CHECK(written == 3u);
  CHECK(ids[0] == PLAYER_ID_P1);
  CHECK(ids[1] == PLAYER_ID_P2);
  CHECK(ids[2] == PLAYER_ID_P4);
  return true;
}

static bool test_active_ids_are_enumerated_in_stable_order(void) {
  PlayerManager manager;
  PlayerId ids[PLAYER_MANAGER_CAPACITY];
  size_t written;

  player_manager_init(&manager);
  CHECK(player_manager_register(&manager, PLAYER_ID_P4) == PLAYER_MANAGER_OK);
  CHECK(player_manager_register(&manager, PLAYER_ID_P2) == PLAYER_MANAGER_OK);
  CHECK(player_manager_register(&manager, PLAYER_ID_P1) == PLAYER_MANAGER_OK);
  CHECK(player_manager_activate(&manager, PLAYER_ID_P4) == PLAYER_MANAGER_OK);
  CHECK(player_manager_activate(&manager, PLAYER_ID_P2) == PLAYER_MANAGER_OK);

  written = player_manager_copy_active_ids(&manager, ids,
                                           PLAYER_MANAGER_CAPACITY);
  CHECK(written == 2u);
  CHECK(ids[0] == PLAYER_ID_P2);
  CHECK(ids[1] == PLAYER_ID_P4);
  return true;
}

static bool test_id_enumeration_respects_output_capacity(void) {
  PlayerManager manager;
  PlayerId ids[2];
  size_t written;

  player_manager_init(&manager);
  CHECK(player_manager_register(&manager, PLAYER_ID_P4) == PLAYER_MANAGER_OK);
  CHECK(player_manager_register(&manager, PLAYER_ID_P3) == PLAYER_MANAGER_OK);
  CHECK(player_manager_register(&manager, PLAYER_ID_P2) == PLAYER_MANAGER_OK);
  CHECK(player_manager_register(&manager, PLAYER_ID_P1) == PLAYER_MANAGER_OK);

  written = player_manager_copy_registered_ids(&manager, ids, 2u);
  CHECK(written == 2u);
  CHECK(ids[0] == PLAYER_ID_P1);
  CHECK(ids[1] == PLAYER_ID_P2);
  return true;
}


static bool test_all_four_players_can_be_active(void) {
  PlayerManager manager;
  PlayerId ids[PLAYER_MANAGER_CAPACITY];
  size_t i;
  size_t written;

  player_manager_init(&manager);
  for (i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    CHECK(player_manager_register(&manager, (PlayerId)i) == PLAYER_MANAGER_OK);
    CHECK(player_manager_activate(&manager, (PlayerId)i) == PLAYER_MANAGER_OK);
  }

  CHECK(player_manager_active_count(&manager) == PLAYER_MANAGER_CAPACITY);
  written = player_manager_copy_active_ids(&manager, ids,
                                           PLAYER_MANAGER_CAPACITY);
  CHECK(written == PLAYER_MANAGER_CAPACITY);
  for (i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    CHECK(ids[i] == (PlayerId)i);
  }
  return true;
}

static bool test_reinitialization_clears_existing_players(void) {
  PlayerManager manager;
  size_t i;

  player_manager_init(&manager);
  CHECK(player_manager_register(&manager, PLAYER_ID_P1) == PLAYER_MANAGER_OK);
  CHECK(player_manager_register(&manager, PLAYER_ID_P2) == PLAYER_MANAGER_OK);
  CHECK(player_manager_activate(&manager, PLAYER_ID_P2) == PLAYER_MANAGER_OK);

  player_manager_init(&manager);
  CHECK(player_manager_registered_count(&manager) == 0u);
  CHECK(player_manager_active_count(&manager) == 0u);
  for (i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    CHECK(player_manager_get(&manager, (PlayerId)i) == NULL);
    CHECK(manager.slots[i].state == PLAYER_LIFECYCLE_UNREGISTERED);
  }
  return true;
}

static bool test_invalid_lookup_ids_return_null(void) {
  PlayerManager manager;

  player_manager_init(&manager);
  CHECK(player_manager_get(&manager, (PlayerId)-1) == NULL);
  CHECK(player_manager_get(&manager, (PlayerId)4) == NULL);
  return true;
}

static bool test_enumeration_handles_null_and_zero_capacity(void) {
  PlayerManager manager;
  PlayerId ids[PLAYER_MANAGER_CAPACITY];

  player_manager_init(&manager);
  CHECK(player_manager_register(&manager, PLAYER_ID_P1) == PLAYER_MANAGER_OK);
  CHECK(player_manager_copy_registered_ids(&manager, NULL,
                                           PLAYER_MANAGER_CAPACITY) == 0u);
  CHECK(player_manager_copy_active_ids(&manager, NULL,
                                       PLAYER_MANAGER_CAPACITY) == 0u);
  CHECK(player_manager_copy_registered_ids(&manager, ids, 0u) == 0u);
  CHECK(player_manager_copy_active_ids(&manager, ids, 0u) == 0u);
  return true;
}

int main(void) {
  static const TestCase tests[] = {
      {"initialization_is_empty", test_initialization_is_empty},
      {"register_each_player", test_register_each_player},
      {"registration_starts_ready", test_registration_starts_ready},
      {"duplicate_registration_is_rejected", test_duplicate_registration_is_rejected},
      {"invalid_ids_are_rejected", test_invalid_ids_are_rejected},
      {"unregistered_player_is_not_visible", test_unregistered_player_is_not_visible},
      {"activation_and_deactivation", test_activation_and_deactivation},
      {"invalid_lifecycle_transitions_are_rejected", test_invalid_lifecycle_transitions_are_rejected},
      {"active_player_must_be_deactivated_before_unregister", test_active_player_must_be_deactivated_before_unregister},
      {"unregister_does_not_change_other_players", test_unregister_does_not_change_other_players},
      {"reregistration_starts_with_clean_state", test_reregistration_starts_with_clean_state},
      {"managers_are_independent", test_managers_are_independent},
      {"null_arguments_are_safe", test_null_arguments_are_safe},
      {"repeated_registration_cycles", test_repeated_registration_cycles},
      {"registered_ids_are_enumerated_in_stable_order", test_registered_ids_are_enumerated_in_stable_order},
      {"active_ids_are_enumerated_in_stable_order", test_active_ids_are_enumerated_in_stable_order},
      {"id_enumeration_respects_output_capacity", test_id_enumeration_respects_output_capacity},
      {"all_four_players_can_be_active", test_all_four_players_can_be_active},
      {"reinitialization_clears_existing_players", test_reinitialization_clears_existing_players},
      {"invalid_lookup_ids_return_null", test_invalid_lookup_ids_return_null},
      {"enumeration_handles_null_and_zero_capacity", test_enumeration_handles_null_and_zero_capacity},
  };
  const size_t test_count = sizeof(tests) / sizeof(tests[0]);
  size_t passed = 0;
  size_t i;

  for (i = 0; i < test_count; ++i) {
    if (tests[i].function()) {
      ++passed;
      printf("[PASS] %s\n", tests[i].name);
    } else {
      fprintf(stderr, "[FAIL] %s\n", tests[i].name);
    }
  }

  printf("%zu/%zu tests passed.\n", passed, test_count);
  return passed == test_count ? 0 : 1;
}
