#include "camera_manager.h"

#include <math.h>
#include <stddef.h>

static bool config_valid(const CameraManagerConfig *config) {
  return config != NULL &&
         isfinite(config->viewport_width) &&
         isfinite(config->viewport_height) &&
         isfinite(config->padding_x) &&
         isfinite(config->padding_y) &&
         config->viewport_width > 0.0 &&
         config->viewport_height > 0.0 &&
         config->padding_x >= 0.0 &&
         config->padding_y >= 0.0 &&
         isfinite(config->mode.split_enter_threshold) &&
         isfinite(config->mode.shared_return_threshold) &&
         config->mode.shared_return_threshold >= 0.0 &&
         config->mode.shared_return_threshold <
             config->mode.split_enter_threshold &&
         config->mode.enter_confirm_frames > 0u &&
         config->mode.return_confirm_frames > 0u;
}

CameraManagerResult camera_manager_init(CameraManager *manager,
                                        const CameraManagerConfig *config,
                                        CameraMode initial_mode) {
  if (manager == NULL || config == NULL)
    return CAMERA_MANAGER_ERROR_NULL_ARGUMENT;
  if (!config_valid(config))
    return CAMERA_MANAGER_ERROR_INVALID_CONFIG;

  CameraManager next = {0};
  next.config = *config;
  if (camera_mode_init(&next.controller, &next.config.mode, initial_mode) !=
      CAMERA_MODE_OK)
    return CAMERA_MANAGER_ERROR_INVALID_CONFIG;
  next.initialized = true;
  *manager = next;
  return CAMERA_MANAGER_OK;
}

CameraManagerResult camera_manager_update(
    CameraManager *manager,
    const CameraPlayerPoint players[PLAYER_MANAGER_CAPACITY],
    CameraManagerFrame *out_frame) {
  if (manager == NULL || players == NULL || out_frame == NULL)
    return CAMERA_MANAGER_ERROR_NULL_ARGUMENT;
  if (!manager->initialized || !config_valid(&manager->config))
    return CAMERA_MANAGER_ERROR_INVALID_CONFIG;

  CameraManagerFrame next = {0};
  next.bounds = camera_group_bounds_compute(players);
  if (!next.bounds.found)
    return CAMERA_MANAGER_ERROR_NO_ACTIVE_PLAYERS;
  if (!camera_group_fit_metric(&next.bounds,
                               manager->config.viewport_width,
                               manager->config.viewport_height,
                               manager->config.padding_x,
                               manager->config.padding_y,
                               &next.fit_metric))
    return CAMERA_MANAGER_ERROR_FIT_METRIC;
  if (camera_mode_update(&manager->controller, &manager->config.mode,
                         next.fit_metric, &next.mode) != CAMERA_MODE_OK)
    return CAMERA_MANAGER_ERROR_MODE_UPDATE;

  *out_frame = next;
  return CAMERA_MANAGER_OK;
}
