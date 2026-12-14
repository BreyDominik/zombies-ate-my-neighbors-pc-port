#include "input_manager.h"

#include <stdio.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #x); return false; } } while (0)

static PlayerInputSample sample(uint32_t actions) {
  return (PlayerInputSample){true, actions, 0, 0, 0, 0};
}

static bool init_has_no_bindings(void) {
  InputManager manager;
  size_t i;
  input_manager_init(&manager);
  for (i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    const InputPlayerBinding *b = input_manager_get_binding(&manager, (PlayerId)i);
    CHECK(b != NULL && !b->gamepad_assigned && !b->keyboard_enabled);
    CHECK(input_manager_get_sample(&manager, (PlayerId)i) == NULL);
  }
  return true;
}

static bool assigns_four_distinct_devices(void) {
  InputManager manager;
  const int32_t ids[4] = {41, 7, 93, 12};
  size_t i;
  input_manager_init(&manager);
  for (i = 0; i < 4u; ++i)
    CHECK(input_manager_assign_gamepad(&manager, (PlayerId)i, ids[i]) == INPUT_MANAGER_OK);
  for (i = 0; i < 4u; ++i) {
    const InputPlayerBinding *b = input_manager_get_binding(&manager, (PlayerId)i);
    CHECK(b != NULL && b->gamepad_assigned && b->gamepad_instance_id == ids[i]);
  }
  return true;
}

static bool device_cannot_be_assigned_twice(void) {
  InputManager manager;
  input_manager_init(&manager);
  CHECK(input_manager_assign_gamepad(&manager, PLAYER_ID_P1, 77) == INPUT_MANAGER_OK);
  CHECK(input_manager_assign_gamepad(&manager, PLAYER_ID_P2, 77) == INPUT_MANAGER_ERROR_DEVICE_ALREADY_ASSIGNED);
  return true;
}

static bool player_requires_explicit_unassign_before_replacement(void) {
  InputManager manager;
  input_manager_init(&manager);
  CHECK(input_manager_assign_gamepad(&manager, PLAYER_ID_P1, 1) == INPUT_MANAGER_OK);
  CHECK(input_manager_assign_gamepad(&manager, PLAYER_ID_P1, 2) == INPUT_MANAGER_ERROR_PLAYER_HAS_GAMEPAD);
  CHECK(input_manager_unassign_gamepad(&manager, PLAYER_ID_P1) == INPUT_MANAGER_OK);
  CHECK(input_manager_assign_gamepad(&manager, PLAYER_ID_P1, 2) == INPUT_MANAGER_OK);
  return true;
}

static bool same_assignment_is_idempotent(void) {
  InputManager manager;
  input_manager_init(&manager);
  CHECK(input_manager_assign_gamepad(&manager, PLAYER_ID_P3, 9) == INPUT_MANAGER_OK);
  CHECK(input_manager_assign_gamepad(&manager, PLAYER_ID_P3, 9) == INPUT_MANAGER_OK);
  CHECK(input_manager_assign_gamepad(&manager, PLAYER_ID_P3, -9) == INPUT_MANAGER_ERROR_INVALID_DEVICE_ID);
  return true;
}

static bool keyboard_and_gamepad_can_coexist(void) {
  InputManager manager;
  const InputPlayerBinding *b;
  input_manager_init(&manager);
  CHECK(input_manager_assign_gamepad(&manager, PLAYER_ID_P1, 123) == INPUT_MANAGER_OK);
  CHECK(input_manager_set_keyboard_enabled(&manager, PLAYER_ID_P1, true) == INPUT_MANAGER_OK);
  b = input_manager_get_binding(&manager, PLAYER_ID_P1);
  CHECK(b != NULL && b->gamepad_assigned && b->keyboard_enabled);
  return true;
}

static bool disconnected_device_releases_assignment_and_sample(void) {
  InputManager manager;
  PlayerInputSample s = sample(0x55u);
  input_manager_init(&manager);
  CHECK(input_manager_assign_gamepad(&manager, PLAYER_ID_P2, 222) == INPUT_MANAGER_OK);
  CHECK(input_manager_publish_sample(&manager, PLAYER_ID_P2, &s) == INPUT_MANAGER_OK);
  CHECK(input_manager_disconnect_gamepad(&manager, 222) == INPUT_MANAGER_OK);
  CHECK(!input_manager_get_binding(&manager, PLAYER_ID_P2)->gamepad_assigned);
  CHECK(input_manager_get_sample(&manager, PLAYER_ID_P2) == NULL);
  CHECK(input_manager_disconnect_gamepad(&manager, 222) == INPUT_MANAGER_ERROR_DEVICE_NOT_ASSIGNED);
  return true;
}

static bool keyboard_source_survives_gamepad_disconnect_but_sample_is_cleared(void) {
  InputManager manager;
  PlayerInputSample s = sample(9u);
  input_manager_init(&manager);
  CHECK(input_manager_set_keyboard_enabled(&manager, PLAYER_ID_P4, true) == INPUT_MANAGER_OK);
  CHECK(input_manager_assign_gamepad(&manager, PLAYER_ID_P4, 444) == INPUT_MANAGER_OK);
  CHECK(input_manager_publish_sample(&manager, PLAYER_ID_P4, &s) == INPUT_MANAGER_OK);
  CHECK(input_manager_disconnect_gamepad(&manager, 444) == INPUT_MANAGER_OK);
  CHECK(input_manager_get_binding(&manager, PLAYER_ID_P4)->keyboard_enabled);
  CHECK(input_manager_get_sample(&manager, PLAYER_ID_P4) == NULL);
  CHECK(input_manager_publish_sample(&manager, PLAYER_ID_P4, &s) == INPUT_MANAGER_OK);
  return true;
}

static bool publishing_requires_a_source_and_valid_sample(void) {
  InputManager manager;
  PlayerInputSample s = sample(1u);
  PlayerInputSample invalid = {0};
  input_manager_init(&manager);
  CHECK(input_manager_publish_sample(&manager, PLAYER_ID_P1, &s) == INPUT_MANAGER_ERROR_NO_INPUT_SOURCE);
  CHECK(input_manager_set_keyboard_enabled(&manager, PLAYER_ID_P1, true) == INPUT_MANAGER_OK);
  CHECK(input_manager_publish_sample(&manager, PLAYER_ID_P1, &invalid) == INPUT_MANAGER_ERROR_INVALID_SAMPLE);
  CHECK(input_manager_publish_sample(&manager, PLAYER_ID_P1, &s) == INPUT_MANAGER_OK);
  return true;
}

static bool begin_frame_clears_stale_samples(void) {
  InputManager manager;
  PlayerInputSample s = sample(3u);
  input_manager_init(&manager);
  CHECK(input_manager_set_keyboard_enabled(&manager, PLAYER_ID_P1, true) == INPUT_MANAGER_OK);
  CHECK(input_manager_set_keyboard_enabled(&manager, PLAYER_ID_P3, true) == INPUT_MANAGER_OK);
  CHECK(input_manager_publish_sample(&manager, PLAYER_ID_P1, &s) == INPUT_MANAGER_OK);
  CHECK(input_manager_publish_sample(&manager, PLAYER_ID_P3, &s) == INPUT_MANAGER_OK);
  CHECK(input_manager_begin_frame(&manager) == INPUT_MANAGER_OK);
  CHECK(input_manager_get_sample(&manager, PLAYER_ID_P1) == NULL);
  CHECK(input_manager_get_sample(&manager, PLAYER_ID_P3) == NULL);
  return true;
}

static bool binding_changes_clear_stale_samples(void) {
  InputManager manager;
  PlayerInputSample s = sample(8u);
  input_manager_init(&manager);
  CHECK(input_manager_set_keyboard_enabled(&manager, PLAYER_ID_P1, true) == INPUT_MANAGER_OK);
  CHECK(input_manager_publish_sample(&manager, PLAYER_ID_P1, &s) == INPUT_MANAGER_OK);
  CHECK(input_manager_assign_gamepad(&manager, PLAYER_ID_P1, 8) == INPUT_MANAGER_OK);
  CHECK(input_manager_get_sample(&manager, PLAYER_ID_P1) == NULL);
  CHECK(input_manager_publish_sample(&manager, PLAYER_ID_P1, &s) == INPUT_MANAGER_OK);
  CHECK(input_manager_set_keyboard_enabled(&manager, PLAYER_ID_P1, false) == INPUT_MANAGER_OK);
  CHECK(input_manager_get_sample(&manager, PLAYER_ID_P1) == NULL);
  return true;
}

static bool invalid_ids_and_nulls_are_rejected(void) {
  InputManager manager;
  PlayerInputSample s = sample(1u);
  input_manager_init(&manager);
  CHECK(input_manager_assign_gamepad(&manager, (PlayerId)4, 1) == INPUT_MANAGER_ERROR_INVALID_ID);
  CHECK(input_manager_set_keyboard_enabled(&manager, (PlayerId)-1, true) == INPUT_MANAGER_ERROR_INVALID_ID);
  CHECK(input_manager_get_binding(&manager, (PlayerId)4) == NULL);
  CHECK(input_manager_publish_sample(&manager, (PlayerId)4, &s) == INPUT_MANAGER_ERROR_INVALID_ID);
  CHECK(input_manager_assign_gamepad(NULL, PLAYER_ID_P1, 1) == INPUT_MANAGER_ERROR_NULL_ARGUMENT);
  CHECK(input_manager_publish_sample(&manager, PLAYER_ID_P1, NULL) == INPUT_MANAGER_ERROR_NULL_ARGUMENT);
  CHECK(input_manager_begin_frame(NULL) == INPUT_MANAGER_ERROR_NULL_ARGUMENT);
  return true;
}

static bool unassign_clears_sample_without_changing_keyboard(void) {
  InputManager manager;
  PlayerInputSample s = sample(6u);
  input_manager_init(&manager);
  CHECK(input_manager_assign_gamepad(&manager, PLAYER_ID_P2, 2) == INPUT_MANAGER_OK);
  CHECK(input_manager_set_keyboard_enabled(&manager, PLAYER_ID_P2, true) == INPUT_MANAGER_OK);
  CHECK(input_manager_publish_sample(&manager, PLAYER_ID_P2, &s) == INPUT_MANAGER_OK);
  CHECK(input_manager_unassign_gamepad(&manager, PLAYER_ID_P2) == INPUT_MANAGER_OK);
  CHECK(input_manager_get_binding(&manager, PLAYER_ID_P2)->keyboard_enabled);
  CHECK(input_manager_get_sample(&manager, PLAYER_ID_P2) == NULL);
  return true;
}

int main(void) {
  const struct { const char *name; bool (*fn)(void); } tests[] = {
    {"init_has_no_bindings", init_has_no_bindings},
    {"assigns_four_distinct_devices", assigns_four_distinct_devices},
    {"device_cannot_be_assigned_twice", device_cannot_be_assigned_twice},
    {"player_requires_explicit_unassign_before_replacement", player_requires_explicit_unassign_before_replacement},
    {"same_assignment_is_idempotent", same_assignment_is_idempotent},
    {"keyboard_and_gamepad_can_coexist", keyboard_and_gamepad_can_coexist},
    {"disconnected_device_releases_assignment_and_sample", disconnected_device_releases_assignment_and_sample},
    {"keyboard_source_survives_gamepad_disconnect_but_sample_is_cleared", keyboard_source_survives_gamepad_disconnect_but_sample_is_cleared},
    {"publishing_requires_a_source_and_valid_sample", publishing_requires_a_source_and_valid_sample},
    {"begin_frame_clears_stale_samples", begin_frame_clears_stale_samples},
    {"binding_changes_clear_stale_samples", binding_changes_clear_stale_samples},
    {"invalid_ids_and_nulls_are_rejected", invalid_ids_and_nulls_are_rejected},
    {"unassign_clears_sample_without_changing_keyboard", unassign_clears_sample_without_changing_keyboard}
  };
  size_t i;
  size_t passed = 0u;
  for (i = 0; i < sizeof(tests) / sizeof(tests[0]); ++i) {
    if (tests[i].fn()) {
      ++passed;
      printf("[PASS] %s\n", tests[i].name);
    } else {
      printf("[FAIL] %s\n", tests[i].name);
    }
  }
  printf("%zu/%zu tests passed.\n", passed, sizeof(tests) / sizeof(tests[0]));
  return passed == sizeof(tests) / sizeof(tests[0]) ? 0 : 1;
}
