#include "runtime_snapshot.h"

#include "port/oam.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
  if (!(condition)) { \
    fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #condition); \
    return false; \
  } \
} while (0)

static bool add_player(FourSurvivorsSession *session, PlayerId id,
                       uint32_t health, bool active) {
  if (four_survivors_session_register_player(session, id, 0, 2, health) !=
      FOUR_SURVIVORS_SESSION_OK)
    return false;
  return !active ||
         four_survivors_session_activate_player(session, id) ==
             FOUR_SURVIVORS_SESSION_OK;
}

static bool bind_player(PlayerRuntimeRegistry *registry, PlayerId id,
                        int slot, uint16_t dp, uint16_t record, uint16_t weapon_record) {
  return player_runtime_registry_bind(registry, id, slot, dp, record,
                                      weapon_record) ==
         PLAYER_RUNTIME_BINDING_OK;
}

static void set_actor(Wram *w, uint16_t record, uint16_t flags,
                      uint16_t x, uint16_t y) {
  wram_w16(w, (uint32_t)record + ACTOR_FLAGS, flags);
  wram_w16(w, (uint32_t)record + ACTOR_X, x);
  wram_w16(w, (uint32_t)record + ACTOR_Y, y);
}

static bool resolves_actual_actor_handles_and_positions(void) {
  FourSurvivorsSession session;
  PlayerRuntimeRegistry registry;
  FourSurvivorsRuntimeSnapshot snapshot;
  Wram w;
  memset(&w, 0, sizeof w);
  four_survivors_session_init(&session);
  player_runtime_registry_init(&registry);
  CHECK(add_player(&session, PLAYER_ID_P1, 10, true));
  CHECK(add_player(&session, PLAYER_ID_P3, 10, true));
  CHECK(bind_player(&registry, PLAYER_ID_P1, 0, 0x2000, 0x185e, 0x1872));
  CHECK(bind_player(&registry, PLAYER_ID_P3, 4, 0x2100, 0x1886, 0x189a));
  set_actor(&w, 0x185e, ACTOR_ACTIVE | ACTOR_DRAW, 321, 654);
  set_actor(&w, 0x1886, ACTOR_ACTIVE | ACTOR_DRAW, 900, 700);
  CHECK(four_survivors_runtime_snapshot_build(&session, &registry, &w,
                                               &snapshot));
  CHECK(snapshot.registered_count == 2 && snapshot.active_count == 2);
  CHECK(snapshot.bound_count == 2 && snapshot.position_count == 2);
  CHECK(snapshot.targetable_count == 2);
  CHECK(snapshot.players[0].position_valid &&
        snapshot.players[0].targetable);
  CHECK(snapshot.players[0].actor_record == 0x185e &&
        snapshot.players[0].weapon_record == 0x1872);
  CHECK(snapshot.players[0].x == 321 && snapshot.players[0].y == 654);
  CHECK(snapshot.players[2].position_valid &&
        snapshot.players[2].actor_record == 0x1886 &&
        snapshot.players[2].weapon_record == 0x189a &&
        snapshot.players[2].x == 900 && snapshot.players[2].y == 700);
  return true;
}

static bool snapshots_all_four_players_with_eight_distinct_actor_records(void) {
  FourSurvivorsSession session;
  PlayerRuntimeRegistry registry;
  FourSurvivorsRuntimeSnapshot snapshot;
  Wram w;
  memset(&w, 0, sizeof w);
  four_survivors_session_init(&session);
  player_runtime_registry_init(&registry);
  const PlayerId ids[] = {
      PLAYER_ID_P1, PLAYER_ID_P2, PLAYER_ID_P3, PLAYER_ID_P4};
  const int slots[] = {0, 2, 4, 6};
  const uint16_t pages[] = {0x2000, 0x2080, 0x2100, 0x2180};
  const uint16_t actors[] = {
      0x185e, 0x1886, 0x18ae, 0x18d6};
  const uint16_t weapons[] = {
      0x1872, 0x189a, 0x18c2, 0x18ea};
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    CHECK(add_player(&session, ids[i], 10, true));
    CHECK(bind_player(&registry, ids[i], slots[i], pages[i],
                      actors[i], weapons[i]));
    set_actor(&w, actors[i], ACTOR_ACTIVE | ACTOR_DRAW,
              (uint16_t)(100 + i * 100), (uint16_t)(200 + i * 100));
  }
  CHECK(four_survivors_runtime_snapshot_build(&session, &registry, &w,
                                               &snapshot));
  CHECK(snapshot.registered_count == 4 && snapshot.active_count == 4);
  CHECK(snapshot.bound_count == 4 && snapshot.position_count == 4);
  CHECK(snapshot.targetable_count == 4);
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    CHECK(snapshot.players[i].runtime_bound);
    CHECK(snapshot.players[i].actor_record == actors[i]);
    CHECK(snapshot.players[i].weapon_record == weapons[i]);
    CHECK(snapshot.players[i].position_valid &&
          snapshot.players[i].targetable);
  }
  return true;
}

static bool ignores_unregistered_ready_and_unbound_players(void) {
  FourSurvivorsSession session;
  PlayerRuntimeRegistry registry;
  FourSurvivorsRuntimeSnapshot snapshot;
  Wram w;
  memset(&w, 0, sizeof w);
  four_survivors_session_init(&session);
  player_runtime_registry_init(&registry);
  CHECK(add_player(&session, PLAYER_ID_P1, 10, false));
  CHECK(add_player(&session, PLAYER_ID_P2, 10, true));
  CHECK(four_survivors_runtime_snapshot_build(&session, &registry, &w,
                                               &snapshot));
  CHECK(snapshot.registered_count == 2 && snapshot.active_count == 1);
  CHECK(snapshot.bound_count == 0 && snapshot.position_count == 0);
  CHECK(snapshot.players[0].registered && !snapshot.players[0].active);
  CHECK(snapshot.players[1].active && !snapshot.players[1].runtime_bound);
  CHECK(!snapshot.players[2].registered && !snapshot.players[2].alive);
  return true;
}

static bool health_zero_and_missing_actor_flags_remove_targetability(void) {
  FourSurvivorsSession session;
  PlayerRuntimeRegistry registry;
  FourSurvivorsRuntimeSnapshot snapshot;
  Wram w;
  memset(&w, 0, sizeof w);
  four_survivors_session_init(&session);
  player_runtime_registry_init(&registry);
  CHECK(add_player(&session, PLAYER_ID_P1, 0, true));
  CHECK(add_player(&session, PLAYER_ID_P2, 10, true));
  CHECK(bind_player(&registry, PLAYER_ID_P1, 0, 0x2000, 0x185e, 0x1872));
  CHECK(bind_player(&registry, PLAYER_ID_P2, 2, 0x2080, 0x1886, 0x189a));
  set_actor(&w, 0x185e, ACTOR_ACTIVE | ACTOR_DRAW, 100, 100);
  set_actor(&w, 0x1886, ACTOR_ACTIVE, 200, 200);
  CHECK(four_survivors_runtime_snapshot_build(&session, &registry, &w,
                                               &snapshot));
  CHECK(!snapshot.players[0].alive && !snapshot.players[0].position_valid);
  CHECK(snapshot.players[1].alive && snapshot.players[1].position_valid);
  CHECK(!snapshot.players[1].targetable);
  CHECK(snapshot.position_count == 1 && snapshot.targetable_count == 0);
  return true;
}

static bool screen_space_actor_is_not_a_world_position(void) {
  FourSurvivorsSession session;
  PlayerRuntimeRegistry registry;
  FourSurvivorsRuntimeSnapshot snapshot;
  Wram w;
  memset(&w, 0, sizeof w);
  four_survivors_session_init(&session);
  player_runtime_registry_init(&registry);
  CHECK(add_player(&session, PLAYER_ID_P4, 10, true));
  CHECK(bind_player(&registry, PLAYER_ID_P4, 6, 0x2180, 0x1aca, 0x1ab6));
  set_actor(&w, 0x1aca, ACTOR_ACTIVE | ACTOR_DRAW | ACTOR_SCREEN_SPACE,
            500, 500);
  CHECK(four_survivors_runtime_snapshot_build(&session, &registry, &w,
                                               &snapshot));
  CHECK(snapshot.players[3].runtime_bound);
  CHECK(!snapshot.players[3].position_valid &&
        !snapshot.players[3].camera_eligible &&
        !snapshot.players[3].targetable);
  return true;
}

static bool rejects_null_inputs(void) {
  FourSurvivorsSession session;
  PlayerRuntimeRegistry registry;
  FourSurvivorsRuntimeSnapshot snapshot;
  Wram w;
  memset(&w, 0, sizeof w);
  four_survivors_session_init(&session);
  player_runtime_registry_init(&registry);
  CHECK(!four_survivors_runtime_snapshot_build(NULL, &registry, &w,
                                                &snapshot));
  CHECK(!four_survivors_runtime_snapshot_build(&session, NULL, &w,
                                                &snapshot));
  CHECK(!four_survivors_runtime_snapshot_build(&session, &registry, NULL,
                                                &snapshot));
  CHECK(!four_survivors_runtime_snapshot_build(&session, &registry, &w, NULL));
  return true;
}

int main(void) {
  const struct { const char *name; bool (*run)(void); } tests[] = {
      {"resolves_actual_actor_handles_and_positions", resolves_actual_actor_handles_and_positions},
      {"snapshots_all_four_players_with_eight_distinct_actor_records", snapshots_all_four_players_with_eight_distinct_actor_records},
      {"ignores_unregistered_ready_and_unbound_players", ignores_unregistered_ready_and_unbound_players},
      {"health_zero_and_missing_actor_flags_remove_targetability", health_zero_and_missing_actor_flags_remove_targetability},
      {"screen_space_actor_is_not_a_world_position", screen_space_actor_is_not_a_world_position},
      {"rejects_null_inputs", rejects_null_inputs},
  };
  unsigned passed = 0;
  for (size_t i = 0; i < sizeof tests / sizeof tests[0]; ++i) {
    if (!tests[i].run()) {
      fprintf(stderr, "FAILED: %s\n", tests[i].name);
      return 1;
    }
    ++passed;
  }
  printf("runtime snapshot: %u/%zu tests passed\n", passed,
         sizeof tests / sizeof tests[0]);
  return 0;
}
