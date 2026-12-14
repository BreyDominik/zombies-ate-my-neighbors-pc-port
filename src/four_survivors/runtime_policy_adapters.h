#ifndef ZAMN_FOUR_SURVIVORS_RUNTIME_POLICY_ADAPTERS_H
#define ZAMN_FOUR_SURVIVORS_RUNTIME_POLICY_ADAPTERS_H

#include "camera_group.h"
#include "runtime_snapshot.h"
#include "spawn_plan.h"
#include "target_select.h"

#ifdef __cplusplus
extern "C" {
#endif

PlayerTargetResult player_target_select_from_runtime(
    int32_t origin_x, int32_t origin_y,
    const FourSurvivorsRuntimeSnapshot *snapshot,
    PlayerId current_target, uint64_t switch_margin);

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
