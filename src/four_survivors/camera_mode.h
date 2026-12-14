#ifndef ZAMN_FOUR_SURVIVORS_CAMERA_MODE_H
#define ZAMN_FOUR_SURVIVORS_CAMERA_MODE_H
#include <stdbool.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef enum {
  CAMERA_MODE_SHARED = 0,
  CAMERA_MODE_SPLIT = 1
} CameraMode;
typedef enum {
  CAMERA_MODE_OK = 0,
  CAMERA_MODE_ERROR_NULL_ARGUMENT,
  CAMERA_MODE_ERROR_INVALID_CONFIG,
  CAMERA_MODE_ERROR_INVALID_METRIC
} CameraModeResult;
/*
 * fit_metric is supplied by a future camera-fit solver. Larger values mean
 * that the active group fits less comfortably in one shared view.
 * Thresholds and confirmation windows are caller-configured; no game-specific
 * distances or frame counts are embedded in this controller.
 */
typedef struct {
  double split_enter_threshold;
  double shared_return_threshold;
  uint32_t enter_confirm_frames;
  uint32_t return_confirm_frames;
} CameraModeConfig;
typedef struct {
  CameraMode mode;
  uint32_t condition_frames;
  bool initialized;
} CameraModeController;
CameraModeResult camera_mode_init(CameraModeController *controller,
                                  const CameraModeConfig *config,
                                  CameraMode initial_mode);
/* Advance one coherent frame and return the current mode through out_mode. */
CameraModeResult camera_mode_update(CameraModeController *controller,
                                    const CameraModeConfig *config,
                                    double fit_metric,
                                    CameraMode *out_mode);
#ifdef __cplusplus
}
#endif
#endif
