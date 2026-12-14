#include "camera_group.h"

#include <math.h>

CameraGroupBounds camera_group_bounds_compute(
    const CameraPlayerPoint players[PLAYER_MANAGER_CAPACITY]) {
  CameraGroupBounds result = {0};
  if (players == NULL) return result;

  int32_t min_x = 0, min_y = 0, max_x = 0, max_y = 0;
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    const CameraPlayerPoint *player = &players[i];
    if (!player->active || player->id != (PlayerId)i) continue;

    if (result.player_count == 0u) {
      min_x = max_x = player->x;
      min_y = max_y = player->y;
    } else {
      if (player->x < min_x) min_x = player->x;
      if (player->x > max_x) max_x = player->x;
      if (player->y < min_y) min_y = player->y;
      if (player->y > max_y) max_y = player->y;
    }
    ++result.player_count;
  }

  if (result.player_count == 0u) return result;

  const int64_t span_x = (int64_t)max_x - min_x;
  const int64_t span_y = (int64_t)max_y - min_y;
  result.min_x = min_x;
  result.min_y = min_y;
  result.max_x = max_x;
  result.max_y = max_y;
  result.span_x = (uint32_t)span_x;
  result.span_y = (uint32_t)span_y;
  result.center_x = (int32_t)((int64_t)min_x + span_x / 2);
  result.center_y = (int32_t)((int64_t)min_y + span_y / 2);
  result.found = true;
  return result;
}

bool camera_group_fit_metric(const CameraGroupBounds *bounds,
                             double viewport_width, double viewport_height,
                             double padding_x, double padding_y,
                             double *fit_metric) {
  if (bounds == NULL || fit_metric == NULL || !bounds->found ||
      !isfinite(viewport_width) || !isfinite(viewport_height) ||
      !isfinite(padding_x) || !isfinite(padding_y) ||
      viewport_width <= 0.0 || viewport_height <= 0.0 ||
      padding_x < 0.0 || padding_y < 0.0)
    return false;

  const double required_width = (double)bounds->span_x + 2.0 * padding_x;
  const double required_height = (double)bounds->span_y + 2.0 * padding_y;
  const double fit_x = required_width / viewport_width;
  const double fit_y = required_height / viewport_height;
  const double metric = fit_x > fit_y ? fit_x : fit_y;
  if (!isfinite(metric)) return false;
  *fit_metric = metric;
  return true;
}
