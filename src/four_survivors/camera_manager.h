#ifndef ZAMN_FOUR_SURVIVORS_CAMERA_MANAGER_H
#define ZAMN_FOUR_SURVIVORS_CAMERA_MANAGER_H

#include "camera_group.h"
#include "camera_mode.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  CameraModeConfig mode;
  double viewport_width;
  double viewport_height;
  double padding_x;
  double padding_y;
} CameraManagerConfig;

typedef struct {
  CameraModeController controller;
  CameraManagerConfig config;
  bool initialized;
} CameraManager;

typedef struct {
  CameraGroupBounds bounds;
  double fit_metric;
  CameraMode mode;
} CameraManagerFrame;

typedef enum {
  CAMERA_MANAGER_OK = 0,
  CAMERA_MANAGER_ERROR_NULL_ARGUMENT,
  CAMERA_MANAGER_ERROR_INVALID_CONFIG,
  CAMERA_MANAGER_ERROR_NO_ACTIVE_PLAYERS,
  CAMERA_MANAGER_ERROR_FIT_METRIC,
  CAMERA_MANAGER_ERROR_MODE_UPDATE
} CameraManagerResult;

/*
 * Compose the four-player group-bounds solver and Shared/Split mode controller.
 * Thresholds, confirmation frames, viewport and padding remain caller-owned.
 * This does not select split layouts or render camera viewports.
 */
CameraManagerResult camera_manager_init(CameraManager *manager,
                                        const CameraManagerConfig *config,
                                        CameraMode initial_mode);

/* One call represents one coherent gameplay frame. Output is unchanged on error. */
CameraManagerResult camera_manager_update(
    CameraManager *manager,
    const CameraPlayerPoint players[PLAYER_MANAGER_CAPACITY],
    CameraManagerFrame *out_frame);

#ifdef __cplusplus
}
#endif

#endif
