#include "lobby.h"

#include <assert.h>
#include <stdio.h>

static void test_initialization_and_empty_lobby(void) {
  FourSurvivorsLobby lobby;
  bool can_start = true;
  assert(four_survivors_lobby_init(&lobby, true) == FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_joined_count(&lobby) == 0u);
  assert(four_survivors_lobby_ready_count(&lobby) == 0u);
  assert(four_survivors_lobby_can_start(&lobby, 1u, &can_start) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(!can_start);
}

static void test_four_logical_players_join_independently(void) {
  FourSurvivorsLobby lobby;
  assert(four_survivors_lobby_init(&lobby, true) == FOUR_SURVIVORS_LOBBY_OK);
  for (unsigned i = 0; i < PLAYER_MANAGER_CAPACITY; ++i)
    assert(four_survivors_lobby_join(&lobby, (PlayerId)i) ==
           FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_joined_count(&lobby) == 4u);
  assert(four_survivors_lobby_is_joined(&lobby, PLAYER_ID_P1));
  assert(four_survivors_lobby_is_joined(&lobby, PLAYER_ID_P4));
  assert(four_survivors_lobby_join(&lobby, PLAYER_ID_P4) ==
         FOUR_SURVIVORS_LOBBY_ERROR_ALREADY_JOINED);
}

static void test_ready_requires_character_selection(void) {
  FourSurvivorsLobby lobby;
  assert(four_survivors_lobby_init(&lobby, true) == FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_join(&lobby, PLAYER_ID_P2) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_set_ready(&lobby, PLAYER_ID_P2, true) ==
         FOUR_SURVIVORS_LOBBY_ERROR_CHARACTER_NOT_SELECTED);
  assert(four_survivors_lobby_select_character(&lobby, PLAYER_ID_P2, 2u) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_set_ready(&lobby, PLAYER_ID_P2, true) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_is_ready(&lobby, PLAYER_ID_P2));
}

static void test_duplicate_character_policy_is_explicit(void) {
  FourSurvivorsLobby unique;
  FourSurvivorsLobby shared;
  assert(four_survivors_lobby_init(&unique, false) == FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_join(&unique, PLAYER_ID_P1) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_join(&unique, PLAYER_ID_P2) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_select_character(&unique, PLAYER_ID_P1, 0u) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_select_character(&unique, PLAYER_ID_P2, 0u) ==
         FOUR_SURVIVORS_LOBBY_ERROR_CHARACTER_SELECTION_REJECTED);

  assert(four_survivors_lobby_init(&shared, true) == FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_join(&shared, PLAYER_ID_P1) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_join(&shared, PLAYER_ID_P2) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_select_character(&shared, PLAYER_ID_P1, 0u) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_select_character(&shared, PLAYER_ID_P2, 0u) ==
         FOUR_SURVIVORS_LOBBY_OK);
  uint16_t p1 = 99u, p2 = 99u;
  assert(four_survivors_lobby_get_character(&shared, PLAYER_ID_P1, &p1) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_get_character(&shared, PLAYER_ID_P2, &p2) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(p1 == 0u && p2 == 0u);
}

static void test_all_joined_players_must_be_ready(void) {
  FourSurvivorsLobby lobby;
  bool can_start = false;
  assert(four_survivors_lobby_init(&lobby, true) == FOUR_SURVIVORS_LOBBY_OK);
  for (unsigned i = 0; i < 2u; ++i) {
    assert(four_survivors_lobby_join(&lobby, (PlayerId)i) ==
           FOUR_SURVIVORS_LOBBY_OK);
    assert(four_survivors_lobby_select_character(&lobby, (PlayerId)i,
                                                  (uint16_t)(i * 2u)) ==
           FOUR_SURVIVORS_LOBBY_OK);
  }
  assert(four_survivors_lobby_set_ready(&lobby, PLAYER_ID_P1, true) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_can_start(&lobby, 2u, &can_start) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(!can_start);
  assert(four_survivors_lobby_set_ready(&lobby, PLAYER_ID_P2, true) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_can_start(&lobby, 2u, &can_start) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(can_start);
}

static void test_minimum_player_count_is_caller_configured(void) {
  FourSurvivorsLobby lobby;
  bool can_start = false;
  assert(four_survivors_lobby_init(&lobby, true) == FOUR_SURVIVORS_LOBBY_OK);
  for (unsigned i = 0; i < 2u; ++i) {
    assert(four_survivors_lobby_join(&lobby, (PlayerId)i) ==
           FOUR_SURVIVORS_LOBBY_OK);
    assert(four_survivors_lobby_select_character(&lobby, (PlayerId)i,
                                                  (uint16_t)(i * 2u)) ==
           FOUR_SURVIVORS_LOBBY_OK);
    assert(four_survivors_lobby_set_ready(&lobby, (PlayerId)i, true) ==
           FOUR_SURVIVORS_LOBBY_OK);
  }
  assert(four_survivors_lobby_can_start(&lobby, 4u, &can_start) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(!can_start);
  assert(four_survivors_lobby_can_start(&lobby, 2u, &can_start) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(can_start);
}

static void test_unready_allows_selection_change(void) {
  FourSurvivorsLobby lobby;
  uint16_t id = 0;
  assert(four_survivors_lobby_init(&lobby, true) == FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_join(&lobby, PLAYER_ID_P3) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_select_character(&lobby, PLAYER_ID_P3, 0u) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_set_ready(&lobby, PLAYER_ID_P3, true) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_select_character(&lobby, PLAYER_ID_P3, 2u) ==
         FOUR_SURVIVORS_LOBBY_ERROR_ALREADY_READY);
  assert(four_survivors_lobby_set_ready(&lobby, PLAYER_ID_P3, false) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_select_character(&lobby, PLAYER_ID_P3, 2u) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_get_character(&lobby, PLAYER_ID_P3, &id) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(id == 2u);
}

static void test_leave_clears_selection_and_ready_state(void) {
  FourSurvivorsLobby lobby;
  uint16_t id = 0;
  assert(four_survivors_lobby_init(&lobby, true) == FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_join(&lobby, PLAYER_ID_P4) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_select_character(&lobby, PLAYER_ID_P4, 2u) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_set_ready(&lobby, PLAYER_ID_P4, true) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_leave(&lobby, PLAYER_ID_P4) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(!four_survivors_lobby_is_joined(&lobby, PLAYER_ID_P4));
  assert(!four_survivors_lobby_is_ready(&lobby, PLAYER_ID_P4));
  assert(four_survivors_lobby_get_character(&lobby, PLAYER_ID_P4, &id) ==
         FOUR_SURVIVORS_LOBBY_ERROR_NOT_JOINED);
  assert(four_survivors_lobby_joined_count(&lobby) == 0u);
}


static void test_four_players_can_ready_with_reused_original_portraits(void) {
  FourSurvivorsLobby lobby;
  bool can_start = false;
  assert(four_survivors_lobby_init(&lobby, true) == FOUR_SURVIVORS_LOBBY_OK);
  for (unsigned i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    const PlayerId player = (PlayerId)i;
    const uint16_t portrait_id = (i & 1u) == 0u ? 0u : 2u;
    assert(four_survivors_lobby_join(&lobby, player) ==
           FOUR_SURVIVORS_LOBBY_OK);
    assert(four_survivors_lobby_select_character(&lobby, player,
                                                  portrait_id) ==
           FOUR_SURVIVORS_LOBBY_OK);
    assert(four_survivors_lobby_set_ready(&lobby, player, true) ==
           FOUR_SURVIVORS_LOBBY_OK);
  }
  assert(four_survivors_lobby_joined_count(&lobby) == 4u);
  assert(four_survivors_lobby_ready_count(&lobby) == 4u);
  assert(four_survivors_lobby_can_start(&lobby, 4u, &can_start) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(can_start);
}

static void test_invalid_minimum_and_invalid_player(void) {
  FourSurvivorsLobby lobby;
  bool can_start = true;
  assert(four_survivors_lobby_init(&lobby, true) == FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_can_start(&lobby, 0u, &can_start) ==
         FOUR_SURVIVORS_LOBBY_ERROR_INVALID_MINIMUM_PLAYERS);
  assert(!can_start);
  assert(four_survivors_lobby_can_start(&lobby, 5u, &can_start) ==
         FOUR_SURVIVORS_LOBBY_ERROR_INVALID_MINIMUM_PLAYERS);
  assert(four_survivors_lobby_join(&lobby, (PlayerId)4) ==
         FOUR_SURVIVORS_LOBBY_ERROR_INVALID_PLAYER);
}

static void test_invalid_lobby_arguments(void) {
  FourSurvivorsLobby lobby;
  bool can_start = false;
  assert(four_survivors_lobby_init(NULL, true) ==
         FOUR_SURVIVORS_LOBBY_ERROR_NULL_ARGUMENT);
  assert(four_survivors_lobby_join(NULL, PLAYER_ID_P1) ==
         FOUR_SURVIVORS_LOBBY_ERROR_NULL_ARGUMENT);
  assert(four_survivors_lobby_init(&lobby, false) == FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_leave(&lobby, PLAYER_ID_P1) ==
         FOUR_SURVIVORS_LOBBY_ERROR_NOT_JOINED);
  assert(four_survivors_lobby_select_character(&lobby, PLAYER_ID_P1, 0u) ==
         FOUR_SURVIVORS_LOBBY_ERROR_NOT_JOINED);
  assert(four_survivors_lobby_set_ready(&lobby, PLAYER_ID_P1, true) ==
         FOUR_SURVIVORS_LOBBY_ERROR_NOT_JOINED);
  assert(four_survivors_lobby_can_start(NULL, 1u, &can_start) ==
         FOUR_SURVIVORS_LOBBY_ERROR_NULL_ARGUMENT);
}


static void test_lobby_character_cycle_wraps_and_respects_ready_state(void) {
  FourSurvivorsLobby lobby;
  uint16_t id = 99u;
  assert(four_survivors_lobby_init(&lobby, true) == FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_join(&lobby, PLAYER_ID_P1) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_cycle_character(&lobby, PLAYER_ID_P1, 1, &id) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(id == 0u);
  assert(four_survivors_lobby_cycle_character(&lobby, PLAYER_ID_P1, 1, &id) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(id == 2u);
  assert(four_survivors_lobby_cycle_character(&lobby, PLAYER_ID_P1, 1, &id) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(id == 0u);
  assert(four_survivors_lobby_cycle_character(&lobby, PLAYER_ID_P1, -1, &id) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(id == 2u);
  assert(four_survivors_lobby_set_ready(&lobby, PLAYER_ID_P1, true) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_cycle_character(&lobby, PLAYER_ID_P1, 1, &id) ==
         FOUR_SURVIVORS_LOBBY_ERROR_ALREADY_READY);
}

static void test_lobby_cycle_reports_no_available_portrait_atomically(void) {
  FourSurvivorsLobby lobby;
  uint16_t id = 77u;
  assert(four_survivors_lobby_init(&lobby, false) == FOUR_SURVIVORS_LOBBY_OK);
  for (unsigned i = 0; i < 3u; ++i)
    assert(four_survivors_lobby_join(&lobby, (PlayerId)i) ==
           FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_select_character(&lobby, PLAYER_ID_P1, 0u) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_select_character(&lobby, PLAYER_ID_P2, 2u) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_cycle_character(&lobby, PLAYER_ID_P3, 1, &id) ==
         FOUR_SURVIVORS_LOBBY_ERROR_NO_AVAILABLE_CHARACTER);
  assert(id == 77u);
  assert(four_survivors_lobby_cycle_character(&lobby, PLAYER_ID_P3, 0, &id) ==
         FOUR_SURVIVORS_LOBBY_ERROR_INVALID_DIRECTION);
}

int main(void) {
  test_initialization_and_empty_lobby();
  test_four_logical_players_join_independently();
  test_ready_requires_character_selection();
  test_duplicate_character_policy_is_explicit();
  test_all_joined_players_must_be_ready();
  test_minimum_player_count_is_caller_configured();
  test_unready_allows_selection_change();
  test_leave_clears_selection_and_ready_state();
  test_four_players_can_ready_with_reused_original_portraits();
  test_invalid_minimum_and_invalid_player();
  test_invalid_lobby_arguments();
  test_lobby_character_cycle_wraps_and_respects_ready_state();
  test_lobby_cycle_reports_no_available_portrait_atomically();
  puts("Four Survivors lobby state: 13/13 tests passed");
  return 0;
}
