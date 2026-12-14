#include "session.h"

#include <stdio.h>

#define CHECK(condition) do { \
  if (!(condition)) { \
    fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #condition); \
    return false; \
  } \
} while (0)

static PlayerInputSample sample(uint32_t actions) {
  PlayerInputSample s = {
      .valid = true, .actions = actions, .move_x = 12, .move_y = -8,
      .aim_x = 0, .aim_y = 0};
  return s;
}

static bool registration_initializes_all_player_stores(void) {
  FourSurvivorsSession session;
  four_survivors_session_init(&session);
  CHECK(four_survivors_session_register_player(&session, PLAYER_ID_P1, 100u,
                                               3u, 10u) ==
        FOUR_SURVIVORS_SESSION_OK);
  const Player *p = four_survivors_session_get_player(&session, PLAYER_ID_P1);
  const PlayerState *s =
      four_survivors_session_get_score_lives(&session, PLAYER_ID_P1);
  const PlayerGameplayState *g =
      four_survivors_session_get_gameplay(&session, PLAYER_ID_P1);
  CHECK(p != NULL && p->state == PLAYER_LIFECYCLE_READY);
  CHECK(s != NULL && s->initialized && s->score == 100u && s->lives == 3u);
  CHECK(g != NULL && g->initialized && g->health == 10u);
  CHECK(four_survivors_session_register_player(&session, PLAYER_ID_P1, 0u,
                                               0u, 0u) ==
        FOUR_SURVIVORS_SESSION_ERROR_ALREADY_REGISTERED);
  return true;
}

static bool active_state_gates_input_publication(void) {
  FourSurvivorsSession session;
  PlayerInputSample s = sample(0x20u);
  four_survivors_session_init(&session);
  CHECK(four_survivors_session_register_player(&session, PLAYER_ID_P2, 0u,
                                               2u, 10u) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_session_publish_input(&session, PLAYER_ID_P2, &s) ==
        FOUR_SURVIVORS_SESSION_ERROR_NOT_ACTIVE);
  CHECK(four_survivors_session_activate_player(&session, PLAYER_ID_P2) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_session_assign_gamepad(&session, PLAYER_ID_P2, 22) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_session_begin_frame(&session) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_session_publish_input(&session, PLAYER_ID_P2, &s) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(selection_cycle_request(&session.selection_cycle, PLAYER_ID_P2,
                                 SELECTION_CYCLE_WEAPON, 1) ==
        SELECTION_CYCLE_OK);
  const PlayerInputSample *published =
      four_survivors_session_get_input(&session, PLAYER_ID_P2);
  CHECK(published != NULL && published->actions == 0x20u);
  CHECK(four_survivors_session_deactivate_player(&session, PLAYER_ID_P2) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(selection_cycle_pending(&session.selection_cycle, PLAYER_ID_P2,
                                SELECTION_CYCLE_WEAPON) == 0);
  CHECK(four_survivors_session_get_input(&session, PLAYER_ID_P2) == NULL);
  CHECK(four_survivors_session_publish_input(&session, PLAYER_ID_P2, &s) ==
        FOUR_SURVIVORS_SESSION_ERROR_NOT_ACTIVE);
  return true;
}

static bool unregister_releases_bindings_and_state(void) {
  FourSurvivorsSession session;
  four_survivors_session_init(&session);
  CHECK(four_survivors_session_register_player(&session, PLAYER_ID_P3, 50u,
                                               1u, 8u) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_session_activate_player(&session, PLAYER_ID_P3) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_session_assign_gamepad(&session, PLAYER_ID_P3, 33) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_session_set_keyboard_enabled(&session, PLAYER_ID_P3,
                                                    true) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(selection_cycle_request(&session.selection_cycle, PLAYER_ID_P3,
                                SELECTION_CYCLE_ITEM, -1) ==
        SELECTION_CYCLE_OK);
  CHECK(four_survivors_session_unregister_player(&session, PLAYER_ID_P3) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_session_get_player(&session, PLAYER_ID_P3) == NULL);
  CHECK(four_survivors_session_get_score_lives(&session, PLAYER_ID_P3) == NULL);
  CHECK(four_survivors_session_get_gameplay(&session, PLAYER_ID_P3) == NULL);
  const InputPlayerBinding *binding =
      input_manager_get_binding(&session.input, PLAYER_ID_P3);
  CHECK(binding != NULL && !binding->gamepad_assigned &&
        !binding->keyboard_enabled);
  CHECK(selection_cycle_pending(&session.selection_cycle, PLAYER_ID_P3,
                                SELECTION_CYCLE_ITEM) == 0);
  CHECK(four_survivors_session_unregister_player(&session, PLAYER_ID_P3) ==
        FOUR_SURVIVORS_SESSION_ERROR_NOT_REGISTERED);
  return true;
}

static bool session_frame_ages_selection_requests(void) {
  FourSurvivorsSession session;
  four_survivors_session_init(&session);
  CHECK(four_survivors_session_register_player(&session, PLAYER_ID_P4, 0u,
                                               2u, 10u) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_session_activate_player(&session, PLAYER_ID_P4) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(selection_cycle_request(&session.selection_cycle, PLAYER_ID_P4,
                                SELECTION_CYCLE_ITEM, -1) ==
        SELECTION_CYCLE_OK);
  for (unsigned int frame = 0; frame < SELECTION_CYCLE_TTL_FRAMES - 1u; ++frame)
    CHECK(four_survivors_session_begin_frame(&session) ==
          FOUR_SURVIVORS_SESSION_OK);
  CHECK(selection_cycle_pending(&session.selection_cycle, PLAYER_ID_P4,
                                SELECTION_CYCLE_ITEM) == -1);
  CHECK(four_survivors_session_begin_frame(&session) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(selection_cycle_pending(&session.selection_cycle, PLAYER_ID_P4,
                                SELECTION_CYCLE_ITEM) == 0);
  return true;
}

static bool four_logical_players_remain_independent(void) {
  FourSurvivorsSession session;
  four_survivors_session_init(&session);
  for (int id = 0; id < (int)PLAYER_MANAGER_CAPACITY; ++id) {
    CHECK(four_survivors_session_register_player(
              &session, (PlayerId)id, (uint64_t)(100 * (id + 1)), 2u, 10u) ==
          FOUR_SURVIVORS_SESSION_OK);
    CHECK(four_survivors_session_activate_player(&session, (PlayerId)id) ==
          FOUR_SURVIVORS_SESSION_OK);
  }
  CHECK(player_manager_active_count(&session.players) == 4u);
  CHECK(four_survivors_session_get_score_lives(&session, PLAYER_ID_P4)->score ==
        400u);
  CHECK(four_survivors_session_get_gameplay(&session, PLAYER_ID_P1)->health ==
        10u);
  return true;
}


static bool queued_cycles_apply_to_each_active_inventory(void) {
  FourSurvivorsSession session;
  PlayerInputSample p1 = {0}, p4 = {0};
  four_survivors_session_init(&session);
  for (int id = 0; id < (int)PLAYER_MANAGER_CAPACITY; ++id) {
    CHECK(four_survivors_session_register_player(&session, (PlayerId)id, 0u,
                                                 2u, 10u) ==
          FOUR_SURVIVORS_SESSION_OK);
    CHECK(four_survivors_session_activate_player(&session, (PlayerId)id) ==
          FOUR_SURVIVORS_SESSION_OK);
  }
  CHECK(player_gameplay_add_weapon(&session.gameplay, PLAYER_ID_P1, 1u, 1u) ==
        PLAYER_GAMEPLAY_OK);
  CHECK(player_gameplay_add_weapon(&session.gameplay, PLAYER_ID_P1, 4u, 1u) ==
        PLAYER_GAMEPLAY_OK);
  CHECK(player_gameplay_add_weapon(&session.gameplay, PLAYER_ID_P4, 7u, 1u) ==
        PLAYER_GAMEPLAY_OK);
  CHECK(four_survivors_session_assign_gamepad(&session, PLAYER_ID_P1, 11) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_session_assign_gamepad(&session, PLAYER_ID_P4, 44) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_session_begin_frame(&session) ==
        FOUR_SURVIVORS_SESSION_OK);
  p1.valid = true;
  p1.actions = PLAYER_ACTION_CYCLE_WEAPON;
  p4.valid = true;
  p4.actions = PLAYER_ACTION_CYCLE_WEAPON;
  CHECK(four_survivors_session_publish_input(&session, PLAYER_ID_P1, &p1) ==
        FOUR_SURVIVORS_SESSION_OK);
  p1.actions = 0u;
  CHECK(four_survivors_session_publish_input(&session, PLAYER_ID_P1, &p1) ==
        FOUR_SURVIVORS_SESSION_OK);
  p1.actions = PLAYER_ACTION_CYCLE_WEAPON;
  CHECK(four_survivors_session_publish_input(&session, PLAYER_ID_P1, &p1) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_session_publish_input(&session, PLAYER_ID_P4, &p4) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(selection_cycle_pending(&session.selection_cycle, PLAYER_ID_P1,
                                SELECTION_CYCLE_WEAPON) == 2);
  CHECK(four_survivors_session_apply_selection_cycles(&session) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_session_get_gameplay(&session, PLAYER_ID_P1)->selected_weapon == 1u);
  CHECK(four_survivors_session_get_gameplay(&session, PLAYER_ID_P4)->selected_weapon == 7u);
  CHECK(selection_cycle_pending(&session.selection_cycle, PLAYER_ID_P1,
                                SELECTION_CYCLE_WEAPON) == 1);
  CHECK(selection_cycle_pending(&session.selection_cycle, PLAYER_ID_P4,
                                SELECTION_CYCLE_WEAPON) == 0);
  CHECK(four_survivors_session_apply_selection_cycles(&session) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_session_get_gameplay(&session, PLAYER_ID_P1)->selected_weapon == 4u);
  CHECK(selection_cycle_pending(&session.selection_cycle, PLAYER_ID_P1,
                                SELECTION_CYCLE_WEAPON) == 0);
  return true;
}

static bool invalid_arguments_are_rejected(void) {
  FourSurvivorsSession session;
  four_survivors_session_init(&session);
  CHECK(four_survivors_session_register_player(&session, (PlayerId)8, 0u, 0u,
                                               0u) ==
        FOUR_SURVIVORS_SESSION_ERROR_INVALID_PLAYER);
  CHECK(four_survivors_session_activate_player(&session, PLAYER_ID_P4) ==
        FOUR_SURVIVORS_SESSION_ERROR_NOT_REGISTERED);
  CHECK(four_survivors_session_begin_frame(NULL) ==
        FOUR_SURVIVORS_SESSION_ERROR_NULL_ARGUMENT);
  return true;
}

static bool published_actions_dispatch_once_and_reset_on_deactivate(void) {
  FourSurvivorsSession session;
  PlayerInputSample sample = {0};
  four_survivors_session_init(&session);
  CHECK(four_survivors_session_register_player(&session, PLAYER_ID_P2, 0u,
                                               2u, 10u) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_session_activate_player(&session, PLAYER_ID_P2) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_session_assign_gamepad(&session, PLAYER_ID_P2, 22) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_session_begin_frame(&session) ==
        FOUR_SURVIVORS_SESSION_OK);
  sample.valid = true;
  sample.actions = PLAYER_ACTION_CYCLE_WEAPON | PLAYER_ACTION_CYCLE_ITEM |
                   PLAYER_ACTION_FIRE | PLAYER_ACTION_USE_ITEM;
  CHECK(four_survivors_session_publish_input(&session, PLAYER_ID_P2, &sample) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(selection_cycle_pending(&session.selection_cycle, PLAYER_ID_P2,
                                SELECTION_CYCLE_WEAPON) == 1);
  CHECK(selection_cycle_pending(&session.selection_cycle, PLAYER_ID_P2,
                                SELECTION_CYCLE_ITEM) == 1);
  CHECK(four_survivors_session_get_pressed_actions(&session, PLAYER_ID_P2) ==
        sample.actions);
  CHECK(four_survivors_session_publish_input(&session, PLAYER_ID_P2, &sample) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(selection_cycle_pending(&session.selection_cycle, PLAYER_ID_P2,
                                SELECTION_CYCLE_WEAPON) == 1);
  CHECK(four_survivors_session_get_pressed_actions(&session, PLAYER_ID_P2) ==
        sample.actions);
  CHECK(four_survivors_session_begin_frame(&session) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_session_get_pressed_actions(&session, PLAYER_ID_P2) ==
        0u);
  CHECK(four_survivors_session_deactivate_player(&session, PLAYER_ID_P2) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(session.action_dispatcher.previous_actions[PLAYER_ID_P2] == 0u);
  CHECK(four_survivors_session_activate_player(&session, PLAYER_ID_P2) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_session_begin_frame(&session) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_session_publish_input(&session, PLAYER_ID_P2, &sample) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(selection_cycle_pending(&session.selection_cycle, PLAYER_ID_P2,
                                SELECTION_CYCLE_WEAPON) == 1);
  return true;
}

static bool gamepad_disconnect_clears_action_edges_and_pending_cycles(void) {
  FourSurvivorsSession session;
  PlayerInputSample sample = {0};
  four_survivors_session_init(&session);
  CHECK(four_survivors_session_register_player(&session, PLAYER_ID_P3, 0u,
                                               2u, 10u) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_session_activate_player(&session, PLAYER_ID_P3) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_session_assign_gamepad(&session, PLAYER_ID_P3, 33) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_session_begin_frame(&session) ==
        FOUR_SURVIVORS_SESSION_OK);
  sample.valid = true;
  sample.actions = PLAYER_ACTION_CYCLE_WEAPON;
  CHECK(four_survivors_session_publish_input(&session, PLAYER_ID_P3, &sample) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(selection_cycle_pending(&session.selection_cycle, PLAYER_ID_P3,
                                SELECTION_CYCLE_WEAPON) == 1);
  CHECK(four_survivors_session_disconnect_gamepad(&session, 33) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(selection_cycle_pending(&session.selection_cycle, PLAYER_ID_P3,
                                SELECTION_CYCLE_WEAPON) == 0);
  CHECK(session.action_dispatcher.previous_actions[PLAYER_ID_P3] == 0u);
  CHECK(four_survivors_session_get_input(&session, PLAYER_ID_P3) == NULL);
  CHECK(four_survivors_session_assign_gamepad(&session, PLAYER_ID_P3, 33) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_session_begin_frame(&session) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_session_publish_input(&session, PLAYER_ID_P3, &sample) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(selection_cycle_pending(&session.selection_cycle, PLAYER_ID_P3,
                                SELECTION_CYCLE_WEAPON) == 1);
  return true;
}

static bool queued_cycle_requests_update_individual_gameplay_selection(void) {
  FourSurvivorsSession session;
  PlayerInputSample sample = {0};
  four_survivors_session_init(&session);
  CHECK(four_survivors_session_register_player(&session, PLAYER_ID_P1, 0u,
                                               2u, 10u) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_session_register_player(&session, PLAYER_ID_P2, 0u,
                                               2u, 10u) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_session_activate_player(&session, PLAYER_ID_P1) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_session_activate_player(&session, PLAYER_ID_P2) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(player_gameplay_add_weapon(&session.gameplay, PLAYER_ID_P1, 2u, 1u) ==
        PLAYER_GAMEPLAY_OK);
  CHECK(player_gameplay_add_weapon(&session.gameplay, PLAYER_ID_P1, 5u, 1u) ==
        PLAYER_GAMEPLAY_OK);
  CHECK(player_gameplay_add_item(&session.gameplay, PLAYER_ID_P2, 11u, 1u) ==
        PLAYER_GAMEPLAY_OK);
  CHECK(four_survivors_session_assign_gamepad(&session, PLAYER_ID_P1, 11) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_session_assign_gamepad(&session, PLAYER_ID_P2, 22) ==
        FOUR_SURVIVORS_SESSION_OK);
  sample.valid = true;
  sample.actions = PLAYER_ACTION_CYCLE_WEAPON;
  CHECK(four_survivors_session_begin_frame(&session) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_session_publish_input(&session, PLAYER_ID_P1, &sample) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(player_gameplay_get(&session.gameplay, PLAYER_ID_P1)->selected_weapon ==
        PLAYER_GAMEPLAY_SELECTION_NONE);
  CHECK(four_survivors_session_apply_selection_cycles(&session) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(player_gameplay_get(&session.gameplay, PLAYER_ID_P1)->selected_weapon ==
        2u);
  CHECK(selection_cycle_pending(&session.selection_cycle, PLAYER_ID_P1,
                                SELECTION_CYCLE_WEAPON) == 0);

  sample.actions = PLAYER_ACTION_CYCLE_ITEM;
  CHECK(four_survivors_session_publish_input(&session, PLAYER_ID_P2, &sample) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_session_apply_selection_cycles(&session) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(player_gameplay_get(&session.gameplay, PLAYER_ID_P2)->selected_item ==
        11u);
  CHECK(player_gameplay_get(&session.gameplay, PLAYER_ID_P1)->selected_weapon ==
        2u);

  sample.actions = 0u;
  CHECK(four_survivors_session_publish_input(&session, PLAYER_ID_P1, &sample) ==
        FOUR_SURVIVORS_SESSION_OK);
  sample.actions = PLAYER_ACTION_CYCLE_WEAPON;
  CHECK(four_survivors_session_publish_input(&session, PLAYER_ID_P1, &sample) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_session_apply_selection_cycles(&session) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(player_gameplay_get(&session.gameplay, PLAYER_ID_P1)->selected_weapon ==
        5u);
  return true;
}

int main(void) {
  const struct { const char *name; bool (*run)(void); } tests[] = {
      {"registration_initializes_all_player_stores", registration_initializes_all_player_stores},
      {"active_state_gates_input_publication", active_state_gates_input_publication},
      {"unregister_releases_bindings_and_state", unregister_releases_bindings_and_state},
      {"four_logical_players_remain_independent", four_logical_players_remain_independent},
      {"session_frame_ages_selection_requests", session_frame_ages_selection_requests},
      {"invalid_arguments_are_rejected", invalid_arguments_are_rejected},
      {"queued_cycles_apply_to_each_active_inventory", queued_cycles_apply_to_each_active_inventory},
      {"published_actions_dispatch_once_and_reset_on_deactivate", published_actions_dispatch_once_and_reset_on_deactivate},
      {"gamepad_disconnect_clears_action_edges_and_pending_cycles", gamepad_disconnect_clears_action_edges_and_pending_cycles},
      {"queued_cycle_requests_update_individual_gameplay_selection", queued_cycle_requests_update_individual_gameplay_selection},
  };
  unsigned passed = 0;
  for (size_t i = 0; i < sizeof tests / sizeof tests[0]; ++i) {
    if (!tests[i].run()) {
      fprintf(stderr, "FAILED: %s\n", tests[i].name);
      return 1;
    }
    ++passed;
  }
  printf("session core: %u/%zu tests passed\n", passed,
         sizeof tests / sizeof tests[0]);
  return 0;
}
