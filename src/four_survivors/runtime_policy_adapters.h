#ifndef ZAMN_FOUR_SURVIVORS_RUNTIME_POLICY_ADAPTERS_H
#define ZAMN_FOUR_SURVIVORS_RUNTIME_POLICY_ADAPTERS_H

#include "camera_group.h"
#include "camera_manager.h"
#include "enemy_spawn_select.h"
#include "runtime_snapshot.h"
#include "spawn_plan.h"
#include "player_proximity.h"
#include "target_select.h"

#ifdef __cplusplus
extern "C" {
#endif

bool player_proximity_any_above_from_runtime(
    int32_t world_y, const FourSurvivorsRuntimeSnapshot *snapshot);

EnemySpawnSelection enemy_spawn_select_from_runtime(
    const FourSurvivorsRuntimeSnapshot *snapshot,
    const EnemySpawnPlace *places, size_t place_count,
    uint64_t near_threshold);

PlayerProximityResult player_proximity_nearest_from_runtime(
    int32_t origin_x, int32_t origin_y,
    const FourSurvivorsRuntimeSnapshot *snapshot,
    bool exclude_player, PlayerId excluded);

PlayerProximityResult player_proximity_nearest_within_axis_span_u16_from_runtime(
    uint16_t origin_x, uint16_t origin_y,
    const FourSurvivorsRuntimeSnapshot *snapshot,
    bool exclude_player, PlayerId excluded, uint16_t axis_span);

PlayerProximityResult player_proximity_nearest_within_axis_span_from_runtime(
    int32_t origin_x, int32_t origin_y,
    const FourSurvivorsRuntimeSnapshot *snapshot,
    bool exclude_player, PlayerId excluded, uint64_t axis_span);

PlayerTargetResult player_target_select_from_runtime(
    int32_t origin_x, int32_t origin_y,
    const FourSurvivorsRuntimeSnapshot *snapshot,
    PlayerId current_target, uint64_t switch_margin);

CameraManagerResult camera_manager_update_from_runtime(
    CameraManager *manager, const FourSurvivorsRuntimeSnapshot *snapshot,
    CameraManagerFrame *out_frame);

bool camera_group_fit_metric_from_runtime(
    const FourSurvivorsRuntimeSnapshot *snapshot,
    double viewport_width, double viewport_height,
    double padding_x, double padding_y, double *fit_metric);

CameraGroupBounds camera_group_bounds_from_runtime(
    const FourSurvivorsRuntimeSnapshot *snapshot);

/* fixed_player_mask names already-positioned players that must not move. */
PlayerSpawnPlan player_spawn_plan_from_runtime(
    const FourSurvivorsRuntimeSnapshot *snapshot, uint8_t fixed_player_mask,
    const PlayerSpawnCandidate *candidates, size_t candidate_count,
    uint64_t minimum_separation_sq);

#ifdef __cplusplus
}
#endif

#endif
