#include "camera_layout.h"

#include <math.h>
#include <stddef.h>

static bool rect_valid(const CameraViewportRect *rect, double screen_width,
                       double screen_height) {
  const double right = rect->x + rect->width;
  const double bottom = rect->y + rect->height;
  return isfinite(rect->x) && isfinite(rect->y) &&
         isfinite(rect->width) && isfinite(rect->height) &&
         rect->x >= 0.0 && rect->y >= 0.0 &&
         rect->width > 0.0 && rect->height > 0.0 &&
         isfinite(right) && isfinite(bottom) &&
         right <= screen_width && bottom <= screen_height;
}

static bool rects_overlap(const CameraViewportRect *a,
                          const CameraViewportRect *b) {
  const double a_right = a->x + a->width;
  const double a_bottom = a->y + a->height;
  const double b_right = b->x + b->width;
  const double b_bottom = b->y + b->height;
  return a->x < b_right && b->x < a_right &&
         a->y < b_bottom && b->y < a_bottom;
}

CameraLayoutResult camera_layout_validate(
    const CameraViewportLayout *layout, double screen_width,
    double screen_height, uint8_t required_player_mask) {
  uint8_t assigned = 0u;
  if (layout == NULL) return CAMERA_LAYOUT_ERROR_NULL_ARGUMENT;
  if (!isfinite(screen_width) || !isfinite(screen_height) ||
      screen_width <= 0.0 || screen_height <= 0.0)
    return CAMERA_LAYOUT_ERROR_INVALID_SCREEN;
  if (layout->viewport_count == 0u ||
      layout->viewport_count > CAMERA_LAYOUT_MAX_VIEWPORTS)
    return CAMERA_LAYOUT_ERROR_INVALID_VIEWPORT_COUNT;
  if (required_player_mask == 0u ||
      (required_player_mask & (uint8_t)~CAMERA_LAYOUT_PLAYER_MASK) != 0u)
    return CAMERA_LAYOUT_ERROR_INVALID_PLAYER_MASK;

  for (uint32_t i = 0; i < layout->viewport_count; ++i) {
    const CameraViewportRect *rect = &layout->viewports[i];
    if (!rect_valid(rect, screen_width, screen_height))
      return CAMERA_LAYOUT_ERROR_INVALID_RECT;
    if (rect->player_mask == 0u ||
        (rect->player_mask & (uint8_t)~CAMERA_LAYOUT_PLAYER_MASK) != 0u)
      return CAMERA_LAYOUT_ERROR_INVALID_PLAYER_MASK;
    if ((assigned & rect->player_mask) != 0u)
      return CAMERA_LAYOUT_ERROR_DUPLICATE_PLAYER;
    assigned |= rect->player_mask;

    for (uint32_t j = 0; j < i; ++j) {
      if (rects_overlap(rect, &layout->viewports[j]))
        return CAMERA_LAYOUT_ERROR_OVERLAPPING_VIEWPORTS;
    }
  }
  if ((assigned & (uint8_t)~required_player_mask) != 0u)
    return CAMERA_LAYOUT_ERROR_UNEXPECTED_PLAYER;
  if (assigned != required_player_mask)
    return CAMERA_LAYOUT_ERROR_MISSING_PLAYER;
  return CAMERA_LAYOUT_OK;
}
