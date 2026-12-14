#include "portrait_plan.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void setup_lobby(FourSurvivorsLobby *lobby) {
  assert(four_survivors_lobby_init(lobby, true) == FOUR_SURVIVORS_LOBBY_OK);
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i)
    assert(four_survivors_lobby_join(lobby, (PlayerId)i) ==
           FOUR_SURVIVORS_LOBBY_OK);
}

static void test_maps_original_character_ids_to_portrait_copy_offsets(void) {
  FourSurvivorsLobby lobby;
  setup_lobby(&lobby);
  assert(four_survivors_lobby_select_character(&lobby, PLAYER_ID_P1, 0) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_select_character(&lobby, PLAYER_ID_P2, 2) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_select_character(&lobby, PLAYER_ID_P3, 0) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_select_character(&lobby, PLAYER_ID_P4, 2) ==
         FOUR_SURVIVORS_LOBBY_OK);
  const uint16_t offsets[PLAYER_MANAGER_CAPACITY] = {0x0200, 0x0400, 0x0600, 0x0800};
  const FourSurvivorsPortraitFramePosition positions[PLAYER_MANAGER_CAPACITY] = {
      {24, 40}, {120, 40}, {24, 144}, {120, 144}};
  FourSurvivorsPortraitPlan plan;
  assert(four_survivors_portrait_plan_build(&lobby, offsets, positions,
                                             &plan) ==
         FOUR_SURVIVORS_PORTRAIT_PLAN_OK);
  const uint16_t expected_x[4] = {0, 4, 0, 4};
  for (size_t i = 0; i < 4; ++i) {
    assert(plan.joined[i]);
    assert(!plan.ready[i]);
    assert(plan.portrait_visible[i]);
    assert(plan.portrait_x[i] == expected_x[i]);
    assert(plan.tilemap_offset[i] == offsets[i]);
    assert(plan.frame_position[i].x == positions[i].x);
    assert(plan.frame_position[i].y == positions[i].y);
  }
}

static void test_unjoined_slots_keep_frame_positions_without_portraits(void) {
  FourSurvivorsLobby lobby;
  assert(four_survivors_lobby_init(&lobby, true) == FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_join(&lobby, PLAYER_ID_P3) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_select_character(&lobby, PLAYER_ID_P3, 2) ==
         FOUR_SURVIVORS_LOBBY_OK);
  const uint16_t offsets[4] = {0x0200, 0x0400, 0x0600, 0x0800};
  const FourSurvivorsPortraitFramePosition positions[4] = {
      {1, 2}, {3, 4}, {5, 6}, {7, 8}};
  FourSurvivorsPortraitPlan plan;
  assert(four_survivors_portrait_plan_build(&lobby, offsets, positions,
                                             &plan) ==
         FOUR_SURVIVORS_PORTRAIT_PLAN_OK);
  assert(!plan.joined[0] && !plan.joined[1]);
  assert(!plan.ready[0] && !plan.ready[1]);
  assert(!plan.portrait_visible[0] && !plan.portrait_visible[1]);
  assert(plan.portrait_visible[2] && plan.portrait_x[2] == 4);
  assert(!plan.portrait_visible[3]);
  assert(plan.frame_position[0].x == 1 && plan.frame_position[3].y == 8);
}

static void test_joined_player_without_selection_keeps_placeholder(void) {
  FourSurvivorsLobby lobby;
  setup_lobby(&lobby);
  const uint16_t offsets[4] = {0x0200, 0x0400, 0x0600, 0x0800};
  const FourSurvivorsPortraitFramePosition positions[4] = {{0}};
  FourSurvivorsPortraitPlan plan;
  memset(&plan, 0x5a, sizeof plan);
  const FourSurvivorsPortraitPlan before = plan;
  assert(four_survivors_portrait_plan_build(&lobby, offsets, positions,
                                             &plan) ==
         FOUR_SURVIVORS_PORTRAIT_PLAN_OK);
  assert(plan.joined[0]);
  assert(!plan.ready[0]);
  assert(!plan.portrait_visible[0]);
  assert(plan.frame_position[0].x == positions[0].x);
  assert(plan.tilemap_offset[0] == offsets[0]);
}

static void test_odd_tilemap_offset_is_rejected_atomically(void) {
  FourSurvivorsLobby lobby;
  setup_lobby(&lobby);
  assert(four_survivors_lobby_select_character(&lobby, PLAYER_ID_P1, 0) ==
         FOUR_SURVIVORS_LOBBY_OK);
  const uint16_t offsets[4] = {0x0200, 0x0401, 0x0600, 0x0800};
  const FourSurvivorsPortraitFramePosition positions[4] = {{0}};
  FourSurvivorsPortraitPlan plan;
  memset(&plan, 0x5a, sizeof plan);
  const FourSurvivorsPortraitPlan before = plan;
  assert(four_survivors_portrait_plan_build(&lobby, offsets, positions,
                                             &plan) ==
         FOUR_SURVIVORS_PORTRAIT_PLAN_ERROR_INVALID_TILEMAP_OFFSET);
  assert(memcmp(&plan, &before, sizeof plan) == 0);
}

static void test_invalid_arguments_and_uninitialized_lobby_fail_closed(void) {
  FourSurvivorsLobby lobby = {0};
  const uint16_t offsets[4] = {0x0200, 0x0400, 0x0600, 0x0800};
  const FourSurvivorsPortraitFramePosition positions[4] = {{0}};
  FourSurvivorsPortraitPlan plan;
  assert(four_survivors_portrait_plan_build(&lobby, offsets, positions,
                                             &plan) ==
         FOUR_SURVIVORS_PORTRAIT_PLAN_ERROR_LOBBY_NOT_INITIALIZED);
  assert(four_survivors_portrait_plan_build(NULL, offsets, positions, &plan) ==
         FOUR_SURVIVORS_PORTRAIT_PLAN_ERROR_NULL_ARGUMENT);
  assert(four_survivors_portrait_plan_build(&lobby, NULL, positions, &plan) ==
         FOUR_SURVIVORS_PORTRAIT_PLAN_ERROR_NULL_ARGUMENT);
  assert(four_survivors_portrait_plan_build(&lobby, offsets, NULL, &plan) ==
         FOUR_SURVIVORS_PORTRAIT_PLAN_ERROR_NULL_ARGUMENT);
  assert(four_survivors_portrait_plan_build(&lobby, offsets, positions, NULL) ==
         FOUR_SURVIVORS_PORTRAIT_PLAN_ERROR_NULL_ARGUMENT);
}


static void test_ready_state_is_included_in_render_plan(void) {
  FourSurvivorsLobby lobby;
  setup_lobby(&lobby);
  for (unsigned i = 0; i < 2u; ++i) {
    assert(four_survivors_lobby_select_character(&lobby, (PlayerId)i,
                                                  (uint16_t)(i * 2u)) ==
           FOUR_SURVIVORS_LOBBY_OK);
  }
  assert(four_survivors_lobby_set_ready(&lobby, PLAYER_ID_P1, true) ==
         FOUR_SURVIVORS_LOBBY_OK);
  const uint16_t offsets[4] = {0x0200, 0x0400, 0x0600, 0x0800};
  const FourSurvivorsPortraitFramePosition positions[4] = {{0}};
  FourSurvivorsPortraitPlan plan;
  assert(four_survivors_portrait_plan_build(&lobby, offsets, positions,
                                             &plan) ==
         FOUR_SURVIVORS_PORTRAIT_PLAN_OK);
  assert(plan.joined[0] && plan.joined[1]);
  assert(plan.ready[0] && !plan.ready[1]);
  assert(plan.portrait_visible[0] && plan.portrait_visible[1]);
}

int main(void) {
  test_maps_original_character_ids_to_portrait_copy_offsets();
  test_unjoined_slots_keep_frame_positions_without_portraits();
  test_joined_player_without_selection_keeps_placeholder();
  test_odd_tilemap_offset_is_rejected_atomically();
  test_invalid_arguments_and_uninitialized_lobby_fail_closed();
  test_ready_state_is_included_in_render_plan();
  puts("Four Survivors portrait render plan: 6/6 tests passed");
  return 0;
}
