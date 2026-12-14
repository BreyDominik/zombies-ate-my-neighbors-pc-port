#include "hud_snapshot.h"

#include <stdio.h>

#define CHECK(condition) do { \
  if (!(condition)) { \
    fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #condition); \
    return false; \
  } \
} while (0)

static bool builds_empty_snapshot(void) {
  FourSurvivorsSession session;
  FourSurvivorsHudSnapshot snapshot;
  four_survivors_session_init(&session);
  CHECK(four_survivors_hud_snapshot_build(&session, &snapshot));
  CHECK(snapshot.visible_count == 0 && snapshot.active_count == 0);
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    CHECK(!snapshot.players[i].visible);
    CHECK(snapshot.players[i].id == (PlayerId)i);
  }
  return true;
}

static bool copies_independent_player_state_and_lifecycle(void) {
  FourSurvivorsSession session;
  FourSurvivorsHudSnapshot snapshot;
  four_survivors_session_init(&session);
  CHECK(four_survivors_session_register_player(&session, PLAYER_ID_P1,
                                                 123456, 3, 8) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_session_register_player(&session, PLAYER_ID_P3,
                                                 9000, 1, 4) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_session_activate_player(&session, PLAYER_ID_P3) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(player_gameplay_add_rescued(&session.gameplay, PLAYER_ID_P3, 7) ==
        PLAYER_GAMEPLAY_OK);
  CHECK(player_gameplay_select_weapon(&session.gameplay, PLAYER_ID_P3, 5) ==
        PLAYER_GAMEPLAY_OK);
  CHECK(player_gameplay_select_item(&session.gameplay, PLAYER_ID_P3, 3) ==
        PLAYER_GAMEPLAY_OK);
  CHECK(four_survivors_hud_snapshot_build(&session, &snapshot));
  CHECK(snapshot.visible_count == 2 && snapshot.active_count == 1);
  CHECK(snapshot.players[0].visible && !snapshot.players[0].active);
  CHECK(snapshot.players[0].score == 123456 &&
        snapshot.players[0].lives == 3 && snapshot.players[0].health == 8);
  CHECK(snapshot.players[2].visible && snapshot.players[2].active);
  CHECK(snapshot.players[2].score == 9000 &&
        snapshot.players[2].lives == 1 && snapshot.players[2].health == 4);
  CHECK(snapshot.players[2].rescued_count == 7);
  CHECK(snapshot.players[2].selected_weapon == 5 &&
        snapshot.players[2].selected_item == 3);
  CHECK(!snapshot.players[1].visible && !snapshot.players[3].visible);
  return true;
}

static bool reflects_updates_on_each_snapshot_build(void) {
  FourSurvivorsSession session;
  FourSurvivorsHudSnapshot snapshot;
  four_survivors_session_init(&session);
  CHECK(four_survivors_session_register_player(&session, PLAYER_ID_P2,
                                                 10, 2, 10) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(player_state_add_score(&session.score_lives, PLAYER_ID_P2, 500) ==
        PLAYER_STATE_OK);
  CHECK(player_state_lose_life(&session.score_lives, PLAYER_ID_P2) ==
        PLAYER_STATE_OK);
  CHECK(player_gameplay_set_health(&session.gameplay, PLAYER_ID_P2, 6) ==
        PLAYER_GAMEPLAY_OK);
  CHECK(four_survivors_hud_snapshot_build(&session, &snapshot));
  CHECK(snapshot.players[1].score == 510);
  CHECK(snapshot.players[1].lives == 1);
  CHECK(snapshot.players[1].health == 6);
  return true;
}

static bool deactivation_changes_active_but_keeps_registered_panel(void) {
  FourSurvivorsSession session;
  FourSurvivorsHudSnapshot snapshot;
  four_survivors_session_init(&session);
  CHECK(four_survivors_session_register_player(&session, PLAYER_ID_P4,
                                                 0, 2, 10) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_session_activate_player(&session, PLAYER_ID_P4) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_session_deactivate_player(&session, PLAYER_ID_P4) ==
        FOUR_SURVIVORS_SESSION_OK);
  CHECK(four_survivors_hud_snapshot_build(&session, &snapshot));
  CHECK(snapshot.visible_count == 1 && snapshot.active_count == 0);
  CHECK(snapshot.players[3].visible && !snapshot.players[3].active);
  return true;
}

static bool rejects_null_arguments(void) {
  FourSurvivorsSession session;
  FourSurvivorsHudSnapshot snapshot;
  four_survivors_session_init(&session);
  CHECK(!four_survivors_hud_snapshot_build(NULL, &snapshot));
  CHECK(!four_survivors_hud_snapshot_build(&session, NULL));
  return true;
}

int main(void) {
  const struct { const char *name; bool (*run)(void); } tests[] = {
      {"builds_empty_snapshot", builds_empty_snapshot},
      {"copies_independent_player_state_and_lifecycle", copies_independent_player_state_and_lifecycle},
      {"reflects_updates_on_each_snapshot_build", reflects_updates_on_each_snapshot_build},
      {"deactivation_changes_active_but_keeps_registered_panel", deactivation_changes_active_but_keeps_registered_panel},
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
  printf("HUD snapshot: %u/%zu tests passed\n", passed,
         sizeof tests / sizeof tests[0]);
  return 0;
}
