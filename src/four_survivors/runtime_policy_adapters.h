#ifndef ZAMN_FOUR_SURVIVORS_RUNTIME_POLICY_ADAPTERS_H
#define ZAMN_FOUR_SURVIVORS_RUNTIME_POLICY_ADAPTERS_H

#include "camera_group.h"
#include "runtime_snapshot.h"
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

#ifdef __cplusplus
}
#endif

#endif
