#include "runtime_policy_adapters.h"

#include "port/oam.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
  if (!(condition)) { \
    fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #condition); \
    return false; \
  } \
} while (0)

static bool setup(FourSurvivorsSession *session, PlayerRuntimeRegistry *registry,
                  Wram *w) {
  memset(w, 0, sizeof *w);
  four_survivors_session_init(session);
  player_runtime_registry_init(registry);
  const PlayerId ids[] = {PLAYER_ID_P1, PLAYER_ID_P3, PLAYER_ID_P4};
  const uint16_t records[] = {0x185e, 0x1886, 0x1aca};
  const uint16_t weapon_records[] = {0x1872, 0x189a, 0x1ab6};
  const int slots[] = {0, 4, 6};
  const uint16_t pages[] = {0x2000, 0x2100, 0x2180};
  const uint16_t xs[] = {100, 300, 900};
  const uint16_t ys[] = {100, 200, 800};
  for (size_t i = 0; i < 3; ++i) {
    if (four_survivors_session_register_player(session, ids[i], 0, 2, 10) !=
            FOUR_SURVIVORS_SESSION_OK ||
        four_survivors_session_activate_player(session, ids[i]) !=
            FOUR_SURVIVORS_SESSION_OK ||
        player_runtime_registry_bind(registry, ids[i], slots[i], pages[i],
                                      records[i], weapon_records[i]) !=
            PLAYER_RUNTIME_BINDING_OK)
      return false;
    wram_w16(w, (uint32_t)records[i] + ACTOR_FLAGS,
             ACTOR_ACTIVE | ACTOR_DRAW);
    wram_w16(w, (uint32_t)records[i] + ACTOR_X, xs[i]);
    wram_w16(w, (uint32_t)records[i] + ACTOR_Y, ys[i]);
  }
  return true;
}

static bool feeds_real_player_positions_into_ai_target_policy(void) {
  FourSurvivorsSession session;
  PlayerRuntimeRegistry registry;
  FourSurvivorsRuntimeSnapshot snapshot;
  Wram w;
  CHECK(setup(&session, &registry, &w));
  CHECK(four_survivors_runtime_snapshot_build(&session, &registry, &w,
                                               &snapshot));
  PlayerTargetResult result =
      player_target_select_from_runtime(0, 0, &snapshot, PLAYER_TARGET_NONE, 0);
  CHECK(result.found && result.target == PLAYER_ID_P1 && result.distance == 200);
  return true;
}

static bool camera_bounds_include_all_camera_eligible_players(void) {
  FourSurvivorsSession session;
  PlayerRuntimeRegistry registry;
  FourSurvivorsRuntimeSnapshot snapshot;
  Wram w;
  CHECK(setup(&session, &registry, &w));
  CHECK(four_survivors_runtime_snapshot_build(&session, &registry, &w,
                                               &snapshot));
  CameraGroupBounds bounds = camera_group_bounds_from_runtime(&snapshot);
  CHECK(bounds.found && bounds.player_count == 3);
  CHECK(bounds.min_x == 100 && bounds.max_x == 900);
  CHECK(bounds.min_y == 100 && bounds.max_y == 800);
  CHECK(bounds.center_x == 500 && bounds.center_y == 450);
  return true;
}

static bool dead_and_undrawn_players_are_excluded_by_policy(void) {
  FourSurvivorsSession session;
  PlayerRuntimeRegistry registry;
  FourSurvivorsRuntimeSnapshot snapshot;
  Wram w;
  CHECK(setup(&session, &registry, &w));
  CHECK(player_gameplay_set_health(&session.gameplay, PLAYER_ID_P1, 0) ==
        PLAYER_GAMEPLAY_OK);
  wram_w16(&w, 0x1886 + ACTOR_FLAGS, ACTOR_ACTIVE);
  CHECK(four_survivors_runtime_snapshot_build(&session, &registry, &w,
                                               &snapshot));
  PlayerTargetResult target =
      player_target_select_from_runtime(0, 0, &snapshot, PLAYER_TARGET_NONE, 0);
  CHECK(target.found && target.target == PLAYER_ID_P4);
  CameraGroupBounds bounds = camera_group_bounds_from_runtime(&snapshot);
  CHECK(bounds.found && bounds.player_count == 2);
  CHECK(bounds.min_x == 300 && bounds.max_x == 900);
  return true;
}

static bool supplemental_spawn_planning_uses_fixed_runtime_positions(void) {
  FourSurvivorsRuntimeSnapshot snapshot = {0};
  snapshot.players[0] = (PlayerRuntimeSnapshot){
      .id = PLAYER_ID_P1, .active = true, .alive = true,
      .position_valid = true, .x = 0, .y = 0};
  snapshot.players[1] = (PlayerRuntimeSnapshot){
      .id = PLAYER_ID_P2, .active = true, .alive = true,
      .position_valid = true, .x = 100, .y = 0};
  const PlayerSpawnCandidate candidates[] = {
      {-100, 0, true, true, true}, {200, 0, true, true, true},
      {10, 0, true, true, true}, {90, 0, true, true, true}};
  PlayerSpawnPlan plan = player_spawn_plan_from_runtime(
      &snapshot, 0x03u, candidates, 4, 100);
  CHECK(plan.found && plan.p3_candidate_index == 0 &&
        plan.p4_candidate_index == 1);
  CHECK(plan.minimum_distance_squared == 10000);
  return true;
}


static bool proximity_adapter_uses_present_runtime_positions(void) {
  FourSurvivorsSession session;
  PlayerRuntimeRegistry registry;
  FourSurvivorsRuntimeSnapshot snapshot;
  Wram w;
  CHECK(setup(&session, &registry, &w));
  player_gameplay_set_health(&session.gameplay, PLAYER_ID_P1, 0);
  wram_w16(&w, 0x1886 + ACTOR_FLAGS, ACTOR_ACTIVE); /* P3 actor: no draw bit. */
  CHECK(four_survivors_runtime_snapshot_build(&session, &registry, &w,
                                               &snapshot));
  PlayerProximityResult nearest =
      player_proximity_nearest_from_runtime(0, 0, &snapshot, false,
                                            PLAYER_ID_P1);
  CHECK(nearest.found && nearest.player == PLAYER_ID_P3);
  CHECK(nearest.distance == 300u);
  return true;
}

static bool proximity_partner_adapter_uses_strict_axis_span(void) {
  FourSurvivorsSession session;
  PlayerRuntimeRegistry registry;
  FourSurvivorsRuntimeSnapshot snapshot;
  Wram w;
  CHECK(setup(&session, &registry, &w));
  CHECK(four_survivors_runtime_snapshot_build(&session, &registry, &w,
                                               &snapshot));
  PlayerProximityResult partner =
      player_proximity_nearest_within_axis_span_from_runtime(
          100, 100, &snapshot, true, PLAYER_ID_P1, 250u);
  CHECK(partner.found && partner.player == PLAYER_ID_P3);
  CHECK(partner.distance == 200u);
  return true;
}

static bool martian_vertical_query_uses_all_present_runtime_players(void) {
  FourSurvivorsRuntimeSnapshot snapshot = {0};
  snapshot.players[0] = (PlayerRuntimeSnapshot){
      .id = PLAYER_ID_P1, .position_valid = true, .y = 100};
  snapshot.players[1] = (PlayerRuntimeSnapshot){
      .id = PLAYER_ID_P2, .position_valid = true, .y = 200};
  snapshot.players[2] = (PlayerRuntimeSnapshot){
      .id = PLAYER_ID_P3, .position_valid = true, .y = 99};
  snapshot.players[3] = (PlayerRuntimeSnapshot){
      .id = PLAYER_ID_P4, .position_valid = false, .y = 0};
  CHECK(player_proximity_any_above_from_runtime(100, &snapshot));
  snapshot.players[2].position_valid = false;
  CHECK(!player_proximity_any_above_from_runtime(100, &snapshot));
  CHECK(!player_proximity_any_above_from_runtime(100, NULL));
  return true;
}

static bool enemy_spawn_selection_uses_nearest_of_all_runtime_players(void) {
  FourSurvivorsRuntimeSnapshot snapshot = {0};
  snapshot.players[0] = (PlayerRuntimeSnapshot){
      .id = PLAYER_ID_P1, .position_valid = true, .x = 0, .y = 0};
  snapshot.players[3] = (PlayerRuntimeSnapshot){
      .id = PLAYER_ID_P4, .position_valid = true, .x = 1000, .y = 0};
  const EnemySpawnPlace places[] = {
      {3, 300, 0, true}, {7, 800, 0, true}, {9, 900, 0, false}};
  const EnemySpawnSelection result =
      enemy_spawn_select_from_runtime(&snapshot, places, 3, 256);
  CHECK(result.found && result.starts);
  CHECK(result.place_index == 7 && result.nearest_player == PLAYER_ID_P4);
  CHECK(result.distance == 200);
  return true;
}

static bool null_snapshot_returns_empty_policy_results(void) {
  PlayerTargetResult target =
      player_target_select_from_runtime(0, 0, NULL, PLAYER_TARGET_NONE, 0);
  CameraGroupBounds bounds = camera_group_bounds_from_runtime(NULL);
  CHECK(!target.found && target.target == PLAYER_TARGET_NONE);
  CHECK(!bounds.found && bounds.player_count == 0);
  return true;
}


static bool camera_manager_adapter_drives_shared_split_from_live_snapshot(void) {
  FourSurvivorsSession session;
  PlayerRuntimeRegistry registry;
  FourSurvivorsRuntimeSnapshot snapshot;
  Wram w;
  CHECK(setup(&session, &registry, &w));
  CHECK(four_survivors_runtime_snapshot_build(&session, &registry, &w,
                                               &snapshot));
  CameraManager manager;
  const CameraManagerConfig config = {
      .mode = {1.1, 0.8, 2u, 2u},
      .viewport_width = 800.0,
      .viewport_height = 600.0,
      .padding_x = 10.0,
      .padding_y = 10.0};
  CHECK(camera_manager_init(&manager, &config, CAMERA_MODE_SHARED) ==
        CAMERA_MANAGER_OK);
  CameraManagerFrame frame = {0};
  CHECK(camera_manager_update_from_runtime(&manager, &snapshot, &frame) ==
        CAMERA_MANAGER_OK);
  CHECK(frame.mode == CAMERA_MODE_SHARED && frame.bounds.player_count == 3u);
  CHECK(camera_manager_update_from_runtime(&manager, &snapshot, &frame) ==
        CAMERA_MANAGER_OK);
  CHECK(frame.mode == CAMERA_MODE_SPLIT);
  wram_w16(&w, 0x1aca + ACTOR_X, 110u);
  wram_w16(&w, 0x1aca + ACTOR_Y, 110u);
  CHECK(four_survivors_runtime_snapshot_build(&session, &registry, &w,
                                               &snapshot));
  CHECK(camera_manager_update_from_runtime(&manager, &snapshot, &frame) ==
        CAMERA_MANAGER_OK);
  CHECK(frame.mode == CAMERA_MODE_SPLIT);
  CHECK(camera_manager_update_from_runtime(&manager, &snapshot, &frame) ==
        CAMERA_MANAGER_OK);
  CHECK(frame.mode == CAMERA_MODE_SHARED);
  return true;
}

static bool camera_manager_adapter_preserves_state_when_no_players(void) {
  FourSurvivorsSession session;
  PlayerRuntimeRegistry registry;
  FourSurvivorsRuntimeSnapshot snapshot;
  Wram w;
  CHECK(setup(&session, &registry, &w));
  const PlayerId registered[] = {PLAYER_ID_P1, PLAYER_ID_P3, PLAYER_ID_P4};
  for (size_t i = 0; i < sizeof registered / sizeof registered[0]; ++i)
    CHECK(player_gameplay_set_health(&session.gameplay, registered[i], 0) ==
          PLAYER_GAMEPLAY_OK);
  CHECK(four_survivors_runtime_snapshot_build(&session, &registry, &w,
                                               &snapshot));
  CameraManager manager;
  const CameraManagerConfig config = {
      .mode = {1.1, 0.8, 2u, 2u},
      .viewport_width = 800.0,
      .viewport_height = 600.0,
      .padding_x = 10.0,
      .padding_y = 10.0};
  CHECK(camera_manager_init(&manager, &config, CAMERA_MODE_SPLIT) ==
        CAMERA_MANAGER_OK);
  CameraManagerFrame frame;
  memset(&frame, 0x5a, sizeof frame);
  CameraManagerFrame before = frame;
  CHECK(camera_manager_update_from_runtime(&manager, &snapshot, &frame) ==
        CAMERA_MANAGER_ERROR_NO_ACTIVE_PLAYERS);
  CHECK(memcmp(&frame, &before, sizeof frame) == 0);
  CHECK(manager.controller.mode == CAMERA_MODE_SPLIT);
  CHECK(manager.controller.condition_frames == 0u);
  CHECK(camera_manager_update_from_runtime(&manager, NULL, &frame) ==
        CAMERA_MANAGER_ERROR_NULL_ARGUMENT);
  return true;
}

static bool camera_fit_metric_adapter_uses_all_runtime_players(void) {
  FourSurvivorsSession session;
  PlayerRuntimeRegistry registry;
  FourSurvivorsRuntimeSnapshot snapshot;
  Wram w;
  double metric = -1.0;
  CHECK(setup(&session, &registry, &w));
  CHECK(four_survivors_runtime_snapshot_build(&session, &registry, &w,
                                               &snapshot));
  CHECK(camera_group_fit_metric_from_runtime(&snapshot, 800.0, 600.0,
                                              10.0, 10.0, &metric));
  CHECK(metric > 1.19 && metric < 1.21);
  return true;
}

static bool camera_fit_metric_adapter_fails_closed_without_players(void) {
  FourSurvivorsRuntimeSnapshot snapshot = {0};
  double metric = 42.0;
  CHECK(!camera_group_fit_metric_from_runtime(&snapshot, 800.0, 600.0,
                                               0.0, 0.0, &metric));
  CHECK(metric == 42.0);
  CHECK(!camera_group_fit_metric_from_runtime(&snapshot, 0.0, 600.0,
                                               0.0, 0.0, &metric));
  return true;
}


static bool proximity_u16_partner_adapter_preserves_world_wrap(void) {
  FourSurvivorsRuntimeSnapshot snapshot = {0};
  snapshot.players[PLAYER_ID_P1].id = PLAYER_ID_P1;
  snapshot.players[PLAYER_ID_P1].position_valid = true;
  snapshot.players[PLAYER_ID_P1].x = 65530;
  snapshot.players[PLAYER_ID_P1].y = 0;
  snapshot.players[PLAYER_ID_P2].id = PLAYER_ID_P2;
  snapshot.players[PLAYER_ID_P2].position_valid = true;
  snapshot.players[PLAYER_ID_P2].x = 4;
  snapshot.players[PLAYER_ID_P2].y = 0;
  const PlayerProximityResult partner =
      player_proximity_nearest_within_axis_span_u16_from_runtime(
          65530u, 0u, &snapshot, true, PLAYER_ID_P1, 0x80u);
  CHECK(partner.found && partner.player == PLAYER_ID_P2);
  CHECK(partner.distance == 10u);
  return true;
}

int main(void) {
  const struct { const char *name; bool (*run)(void); } tests[] = {
      {"feeds_real_player_positions_into_ai_target_policy", feeds_real_player_positions_into_ai_target_policy},
      {"camera_bounds_include_all_camera_eligible_players", camera_bounds_include_all_camera_eligible_players},
      {"dead_and_undrawn_players_are_excluded_by_policy", dead_and_undrawn_players_are_excluded_by_policy},
      {"supplemental_spawn_planning_uses_fixed_runtime_positions", supplemental_spawn_planning_uses_fixed_runtime_positions},
      {"null_snapshot_returns_empty_policy_results", null_snapshot_returns_empty_policy_results},
      {"enemy_spawn_selection_uses_nearest_of_all_runtime_players", enemy_spawn_selection_uses_nearest_of_all_runtime_players},
      {"martian_vertical_query_uses_all_present_runtime_players", martian_vertical_query_uses_all_present_runtime_players},
      {"proximity_adapter_uses_present_runtime_positions", proximity_adapter_uses_present_runtime_positions},
      {"proximity_partner_adapter_uses_strict_axis_span", proximity_partner_adapter_uses_strict_axis_span},
      {"camera_fit_metric_adapter_uses_all_runtime_players", camera_fit_metric_adapter_uses_all_runtime_players},
      {"camera_manager_adapter_drives_shared_split_from_live_snapshot", camera_manager_adapter_drives_shared_split_from_live_snapshot},
      {"camera_manager_adapter_preserves_state_when_no_players", camera_manager_adapter_preserves_state_when_no_players},
      {"camera_fit_metric_adapter_fails_closed_without_players", camera_fit_metric_adapter_fails_closed_without_players},
      {"proximity_u16_partner_adapter_preserves_world_wrap", proximity_u16_partner_adapter_preserves_world_wrap},
  };
  unsigned passed = 0;
  for (size_t i = 0; i < sizeof tests / sizeof tests[0]; ++i) {
    if (!tests[i].run()) {
      fprintf(stderr, "FAILED: %s\n", tests[i].name);
      return 1;
    }
    ++passed;
  }
  printf("runtime policy adapters: %u/%zu tests passed\n", passed,
         sizeof tests / sizeof tests[0]);
  return 0;
}
