#ifndef ZAMN_FOUR_SURVIVORS_CAMERA_LAYOUT_H
#define ZAMN_FOUR_SURVIVORS_CAMERA_LAYOUT_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CAMERA_LAYOUT_MAX_VIEWPORTS 4u
#define CAMERA_LAYOUT_PLAYER_MASK 0x0fu

typedef struct {
  double x;
  double y;
  double width;
  double height;
  uint8_t player_mask;
} CameraViewportRect;

typedef struct {
  uint32_t viewport_count;
  CameraViewportRect viewports[CAMERA_LAYOUT_MAX_VIEWPORTS];
} CameraViewportLayout;

typedef enum {
  CAMERA_LAYOUT_OK = 0,
  CAMERA_LAYOUT_ERROR_NULL_ARGUMENT,
  CAMERA_LAYOUT_ERROR_INVALID_SCREEN,
  CAMERA_LAYOUT_ERROR_INVALID_VIEWPORT_COUNT,
  CAMERA_LAYOUT_ERROR_INVALID_RECT,
  CAMERA_LAYOUT_ERROR_INVALID_PLAYER_MASK,
  CAMERA_LAYOUT_ERROR_DUPLICATE_PLAYER,
  CAMERA_LAYOUT_ERROR_MISSING_PLAYER,
  CAMERA_LAYOUT_ERROR_UNEXPECTED_PLAYER,
  CAMERA_LAYOUT_ERROR_OVERLAPPING_VIEWPORTS
} CameraLayoutResult;

/*
 * Validate a caller-defined partition of required players into non-overlapping
 * viewports. The module does not choose horizontal, vertical or quadrant layouts.
 * Touching viewport edges are allowed.
 */
CameraLayoutResult camera_layout_validate(
    const CameraViewportLayout *layout, double screen_width,
    double screen_height, uint8_t required_player_mask);

#ifdef __cplusplus
}
#endif

#endif
