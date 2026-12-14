#ifndef ZAMN_FOUR_SURVIVORS_CAMERA_GROUP_H
#define ZAMN_FOUR_SURVIVORS_CAMERA_GROUP_H

#include "player_manager.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  PlayerId id;
  int32_t x;
  int32_t y;
  bool active;
} CameraPlayerPoint;

typedef struct {
  int32_t min_x;
  int32_t min_y;
  int32_t max_x;
  int32_t max_y;
  int32_t center_x;
  int32_t center_y;
  uint32_t span_x;
  uint32_t span_y;
  uint32_t player_count;
  bool found;
} CameraGroupBounds;

/*
 * Compute an axis-aligned bounding box and its integer midpoint from all
 * active, correctly indexed players. Coordinates must already share one
 * normalized world-space coordinate system; this function does not unwrap
 * SNES screen/map coordinates or access camera/WRAM state.
 */
CameraGroupBounds camera_group_bounds_compute(
    const CameraPlayerPoint players[PLAYER_MANAGER_CAPACITY]);

#ifdef __cplusplus
}
#endif

#endif
