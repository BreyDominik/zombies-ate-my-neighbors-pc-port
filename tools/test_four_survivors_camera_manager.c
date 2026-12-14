#include "camera_manager.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static CameraManagerConfig config(void) {
  CameraManagerConfig value = {
      .mode = {1.2, 0.8, 2u, 2u},
      .viewport_width = 100.0,
      .viewport_height = 80.0,
      .padding_x = 5.0,
      .padding_y = 5.0};
  return value;
}

static void set_player(CameraPlayerPoint *p, PlayerId id, int32_t x,
                       int32_t y, bool active) {
  p->id = id;
  p->x = x;
  p->y = y;
  p->active = active;
}

static void test_four_player_bounds_drive_split_and_return(void) {
  CameraManager manager;
  CameraManagerFrame frame;
  CameraPlayerPoint players[PLAYER_MANAGER_CAPACITY] = {0};
  const CameraManagerConfig cfg = config();
  assert(camera_manager_init(&manager, &cfg, CAMERA_MODE_SHARED) ==
         CAMERA_MANAGER_OK);
  set_player(&players[0], PLAYER_ID_P1, 0, 0, true);
  set_player(&players[1], PLAYER_ID_P2, 10, 0, true);
  set_player(&players[2], PLAYER_ID_P3, 0, 10, true);
  set_player(&players[3], PLAYER_ID_P4, 10, 10, true);

  assert(camera_manager_update(&manager, players, &frame) == CAMERA_MANAGER_OK);
  assert(frame.bounds.player_count == 4u);
  assert(frame.mode == CAMERA_MODE_SHARED);

  set_player(&players[3], PLAYER_ID_P4, 200, 200, true);
  assert(camera_manager_update(&manager, players, &frame) == CAMERA_MANAGER_OK);
  assert(frame.mode == CAMERA_MODE_SHARED);
  assert(camera_manager_update(&manager, players, &frame) == CAMERA_MANAGER_OK);
  assert(frame.mode == CAMERA_MODE_SPLIT);

  set_player(&players[3], PLAYER_ID_P4, 10, 10, true);
  assert(camera_manager_update(&manager, players, &frame) == CAMERA_MANAGER_OK);
  assert(frame.mode == CAMERA_MODE_SPLIT);
  assert(camera_manager_update(&manager, players, &frame) == CAMERA_MANAGER_OK);
  assert(frame.mode == CAMERA_MODE_SHARED);
}

static void test_inactive_player_is_excluded_from_group_bounds(void) {
  CameraManager manager;
  CameraManagerFrame frame;
  CameraPlayerPoint players[PLAYER_MANAGER_CAPACITY] = {0};
  const CameraManagerConfig cfg = config();
  assert(camera_manager_init(&manager, &cfg, CAMERA_MODE_SHARED) ==
         CAMERA_MANAGER_OK);
  set_player(&players[0], PLAYER_ID_P1, 0, 0, true);
  set_player(&players[1], PLAYER_ID_P2, 10, 10, true);
  set_player(&players[2], PLAYER_ID_P3, 500, 500, false);
  set_player(&players[3], PLAYER_ID_P4, 900, 900, false);
  assert(camera_manager_update(&manager, players, &frame) == CAMERA_MANAGER_OK);
  assert(frame.bounds.player_count == 2u);
  assert(frame.mode == CAMERA_MODE_SHARED);
}

static void test_no_active_players_preserves_output_and_mode(void) {
  CameraManager manager;
  CameraManagerFrame frame;
  CameraPlayerPoint players[PLAYER_MANAGER_CAPACITY] = {0};
  const CameraManagerConfig cfg = config();
  memset(&frame, 0x5a, sizeof frame);
  CameraManagerFrame before = frame;
  assert(camera_manager_init(&manager, &cfg, CAMERA_MODE_SPLIT) ==
         CAMERA_MANAGER_OK);
  assert(camera_manager_update(&manager, players, &frame) ==
         CAMERA_MANAGER_ERROR_NO_ACTIVE_PLAYERS);
  assert(memcmp(&frame, &before, sizeof frame) == 0);
  assert(manager.controller.mode == CAMERA_MODE_SPLIT);
  assert(manager.controller.condition_frames == 0u);
}

static void test_invalid_configuration_is_rejected_atomically(void) {
  CameraManager manager;
  const CameraManagerConfig good = config();
  const CameraManagerConfig bad_viewport = {
      .mode = {1.2, 0.8, 2u, 2u},
      .viewport_width = 0.0,
      .viewport_height = 80.0,
      .padding_x = 5.0,
      .padding_y = 5.0};
  memset(&manager, 0x5a, sizeof manager);
  CameraManager before = manager;
  assert(camera_manager_init(&manager, &bad_viewport, CAMERA_MODE_SHARED) ==
         CAMERA_MANAGER_ERROR_INVALID_CONFIG);
  assert(memcmp(&manager, &before, sizeof manager) == 0);
  assert(camera_manager_init(&manager, &good, CAMERA_MODE_SHARED) ==
         CAMERA_MANAGER_OK);
}

static void test_null_arguments_fail_closed(void) {
  CameraManager manager;
  CameraManagerFrame frame;
  CameraPlayerPoint players[PLAYER_MANAGER_CAPACITY] = {0};
  const CameraManagerConfig cfg = config();
  assert(camera_manager_init(NULL, &cfg, CAMERA_MODE_SHARED) ==
         CAMERA_MANAGER_ERROR_NULL_ARGUMENT);
  assert(camera_manager_init(&manager, NULL, CAMERA_MODE_SHARED) ==
         CAMERA_MANAGER_ERROR_NULL_ARGUMENT);
  assert(camera_manager_init(&manager, &cfg, CAMERA_MODE_SHARED) ==
         CAMERA_MANAGER_OK);
  assert(camera_manager_update(NULL, players, &frame) ==
         CAMERA_MANAGER_ERROR_NULL_ARGUMENT);
  assert(camera_manager_update(&manager, NULL, &frame) ==
         CAMERA_MANAGER_ERROR_NULL_ARGUMENT);
  assert(camera_manager_update(&manager, players, NULL) ==
         CAMERA_MANAGER_ERROR_NULL_ARGUMENT);
}

int main(void) {
  test_four_player_bounds_drive_split_and_return();
  test_inactive_player_is_excluded_from_group_bounds();
  test_no_active_players_preserves_output_and_mode();
  test_invalid_configuration_is_rejected_atomically();
  test_null_arguments_fail_closed();
  puts("Four Survivors camera manager: 5/5 tests passed");
  return 0;
}
