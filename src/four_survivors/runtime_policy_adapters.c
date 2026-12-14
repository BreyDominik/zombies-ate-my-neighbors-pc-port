#include "runtime_policy_adapters.h"


bool player_proximity_any_above_from_runtime(
    int32_t world_y, const FourSurvivorsRuntimeSnapshot *snapshot) {
  if (snapshot == NULL) return false;
  PlayerProximityCandidate candidates[PLAYER_MANAGER_CAPACITY] = {0};
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    const PlayerRuntimeSnapshot *player = &snapshot->players[i];
    candidates[i].id = (PlayerId)i;
    candidates[i].y = player->y;
    candidates[i].present = player->position_valid;
  }
  return player_proximity_any_above(world_y, candidates);
}

EnemySpawnSelection enemy_spawn_select_from_runtime(
    const FourSurvivorsRuntimeSnapshot *snapshot,
    const EnemySpawnPlace *places, size_t place_count,
    uint64_t near_threshold) {
  if (snapshot == NULL) {
    EnemySpawnSelection none = {
        UINT16_MAX, PLAYER_PROXIMITY_NONE, UINT64_MAX, false, false};
    return none;
  }
  PlayerProximityCandidate candidates[PLAYER_MANAGER_CAPACITY] = {0};
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    const PlayerRuntimeSnapshot *player = &snapshot->players[i];
    candidates[i].id = (PlayerId)i;
    candidates[i].x = player->x;
    candidates[i].y = player->y;
    candidates[i].present = player->position_valid;
  }
  return enemy_spawn_select_nearest(places, place_count, candidates,
                                    near_threshold);
}

PlayerProximityResult player_proximity_nearest_from_runtime(
    int32_t origin_x, int32_t origin_y,
    const FourSurvivorsRuntimeSnapshot *snapshot,
    bool exclude_player, PlayerId excluded) {
  PlayerProximityResult none = {PLAYER_PROXIMITY_NONE, UINT64_MAX, false};
  if (snapshot == NULL) return none;
  PlayerProximityCandidate candidates[PLAYER_MANAGER_CAPACITY] = {0};
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    const PlayerRuntimeSnapshot *player = &snapshot->players[i];
    candidates[i].id = (PlayerId)i;
    candidates[i].x = player->x;
    candidates[i].y = player->y;
    candidates[i].present = player->position_valid;
  }
  return player_proximity_nearest_chebyshev(origin_x, origin_y, candidates,
                                             exclude_player, excluded);
}


PlayerProximityResult player_proximity_nearest_within_axis_span_u16_from_runtime(
    uint16_t origin_x, uint16_t origin_y,
    const FourSurvivorsRuntimeSnapshot *snapshot,
    bool exclude_player, PlayerId excluded, uint16_t axis_span) {
  PlayerProximityResult none = {PLAYER_PROXIMITY_NONE, UINT64_MAX, false};
  if (snapshot == NULL) return none;
  PlayerProximityCandidate candidates[PLAYER_MANAGER_CAPACITY] = {0};
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    const PlayerRuntimeSnapshot *player = &snapshot->players[i];
    candidates[i].id = (PlayerId)i;
    candidates[i].x = player->x;
    candidates[i].y = player->y;
    candidates[i].present = player->position_valid;
  }
  return player_proximity_nearest_within_axis_span_u16(
      origin_x, origin_y, candidates, exclude_player, excluded, axis_span);
}

PlayerProximityResult player_proximity_nearest_within_axis_span_from_runtime(
    int32_t origin_x, int32_t origin_y,
    const FourSurvivorsRuntimeSnapshot *snapshot,
    bool exclude_player, PlayerId excluded, uint64_t axis_span) {
  PlayerProximityResult none = {PLAYER_PROXIMITY_NONE, UINT64_MAX, false};
  if (snapshot == NULL) return none;
  PlayerProximityCandidate candidates[PLAYER_MANAGER_CAPACITY] = {0};
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    const PlayerRuntimeSnapshot *player = &snapshot->players[i];
    candidates[i].id = (PlayerId)i;
    candidates[i].x = player->x;
    candidates[i].y = player->y;
    candidates[i].present = player->position_valid;
  }
  return player_proximity_nearest_within_axis_span(
      origin_x, origin_y, candidates, exclude_player, excluded, axis_span);
}

PlayerTargetResult player_target_select_from_runtime(
    int32_t origin_x, int32_t origin_y,
    const FourSurvivorsRuntimeSnapshot *snapshot,
    PlayerId current_target, uint64_t switch_margin) {
  PlayerTargetResult none = {PLAYER_TARGET_NONE, UINT64_MAX, false};
  if (snapshot == NULL) return none;

  PlayerTargetCandidate candidates[PLAYER_MANAGER_CAPACITY] = {0};
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    const PlayerRuntimeSnapshot *player = &snapshot->players[i];
    candidates[i].id = (PlayerId)i;
    candidates[i].x = player->x;
    candidates[i].y = player->y;
    candidates[i].active = player->active;
    candidates[i].alive = player->alive;
    candidates[i].targetable = player->targetable;
  }
  return player_target_select(origin_x, origin_y, candidates, current_target,
                              switch_margin);
}


CameraManagerResult camera_manager_update_from_runtime(
    CameraManager *manager, const FourSurvivorsRuntimeSnapshot *snapshot,
    CameraManagerFrame *out_frame) {
  if (manager == NULL || snapshot == NULL || out_frame == NULL)
    return CAMERA_MANAGER_ERROR_NULL_ARGUMENT;
  CameraPlayerPoint players[PLAYER_MANAGER_CAPACITY] = {0};
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    const PlayerRuntimeSnapshot *player = &snapshot->players[i];
    players[i].id = (PlayerId)i;
    players[i].x = player->x;
    players[i].y = player->y;
    players[i].active = player->camera_eligible;
  }
  return camera_manager_update(manager, players, out_frame);
}

bool camera_group_fit_metric_from_runtime(
    const FourSurvivorsRuntimeSnapshot *snapshot,
    double viewport_width, double viewport_height,
    double padding_x, double padding_y, double *fit_metric) {
  if (snapshot == NULL || fit_metric == NULL) return false;
  const CameraGroupBounds bounds = camera_group_bounds_from_runtime(snapshot);
  return camera_group_fit_metric(&bounds, viewport_width, viewport_height,
                                 padding_x, padding_y, fit_metric);
}

CameraGroupBounds camera_group_bounds_from_runtime(
    const FourSurvivorsRuntimeSnapshot *snapshot) {
  CameraGroupBounds empty = {0};
  if (snapshot == NULL) return empty;

  CameraPlayerPoint players[PLAYER_MANAGER_CAPACITY] = {0};
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    const PlayerRuntimeSnapshot *player = &snapshot->players[i];
    players[i].id = (PlayerId)i;
    players[i].x = player->x;
    players[i].y = player->y;
    players[i].active = player->camera_eligible;
  }
  return camera_group_bounds_compute(players);
}

PlayerSpawnPlan player_spawn_plan_from_runtime(
    const FourSurvivorsRuntimeSnapshot *snapshot, uint8_t fixed_player_mask,
    const PlayerSpawnCandidate *candidates, size_t candidate_count,
    uint64_t minimum_separation_sq) {
  PlayerSpawnPlan none = {0u, 0u, 0u, false};
  if (snapshot == NULL) return none;

  PlayerSpawnOccupant occupants[PLAYER_MANAGER_CAPACITY] = {0};
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    if ((fixed_player_mask & (uint8_t)(1u << i)) == 0) continue;
    const PlayerRuntimeSnapshot *player = &snapshot->players[i];
    if (!player->position_valid) continue;
    occupants[i].occupied = true;
    occupants[i].x = player->x;
    occupants[i].y = player->y;
  }
  return player_spawn_plan_supplemental(
      occupants, PLAYER_MANAGER_CAPACITY, candidates, candidate_count,
      minimum_separation_sq);
}
