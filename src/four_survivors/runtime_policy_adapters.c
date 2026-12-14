#include "runtime_policy_adapters.h"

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
