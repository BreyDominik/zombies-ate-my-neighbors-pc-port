#include "camera_mode.h"
#include <math.h>
#include <stddef.h>
static bool config_valid(const CameraModeConfig *config) {
  return config != NULL &&
         isfinite(config->split_enter_threshold) &&
         isfinite(config->shared_return_threshold) &&
         config->shared_return_threshold >= 0.0 &&
         config->split_enter_threshold >= 0.0 &&
         config->shared_return_threshold < config->split_enter_threshold &&
         config->enter_confirm_frames > 0u &&
         config->return_confirm_frames > 0u;
}
CameraModeResult camera_mode_init(CameraModeController *controller,
                                  const CameraModeConfig *config,
                                  CameraMode initial_mode) {
  if (controller == NULL || config == NULL)
    return CAMERA_MODE_ERROR_NULL_ARGUMENT;
  if (!config_valid(config) ||
      (initial_mode != CAMERA_MODE_SHARED && initial_mode != CAMERA_MODE_SPLIT))
    return CAMERA_MODE_ERROR_INVALID_CONFIG;
  controller->mode = initial_mode;
  controller->condition_frames = 0u;
  controller->initialized = true;
  return CAMERA_MODE_OK;
}
CameraModeResult camera_mode_update(CameraModeController *controller,
                                    const CameraModeConfig *config,
                                    double fit_metric,
                                    CameraMode *out_mode) {
  bool condition;
  uint32_t required;
  if (controller == NULL || config == NULL || out_mode == NULL)
    return CAMERA_MODE_ERROR_NULL_ARGUMENT;
  if (!controller->initialized || !config_valid(config))
    return CAMERA_MODE_ERROR_INVALID_CONFIG;
  if (!isfinite(fit_metric) || fit_metric < 0.0)
    return CAMERA_MODE_ERROR_INVALID_METRIC;
  if (controller->mode == CAMERA_MODE_SHARED) {
    condition = fit_metric > config->split_enter_threshold;
    required = config->enter_confirm_frames;
  } else if (controller->mode == CAMERA_MODE_SPLIT) {
    condition = fit_metric < config->shared_return_threshold;
    required = config->return_confirm_frames;
  } else {
    return CAMERA_MODE_ERROR_INVALID_CONFIG;
  }
  if (!condition) {
    controller->condition_frames = 0u;
  } else if (controller->condition_frames < required) {
    ++controller->condition_frames;
  }
  if (condition && controller->condition_frames >= required) {
    controller->mode = controller->mode == CAMERA_MODE_SHARED
                           ? CAMERA_MODE_SPLIT : CAMERA_MODE_SHARED;
    controller->condition_frames = 0u;
  }
  *out_mode = controller->mode;
  return CAMERA_MODE_OK;
}
