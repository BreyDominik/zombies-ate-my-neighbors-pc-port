#include "camera_layout.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void test_shared_viewport_can_cover_all_four_players(void) {
  const CameraViewportLayout layout = {
      .viewport_count = 1u,
      .viewports = {{0.0, 0.0, 1280.0, 720.0, 0x0fu}}};
  assert(camera_layout_validate(&layout, 1280.0, 720.0, 0x0fu) ==
         CAMERA_LAYOUT_OK);
}

static void test_caller_can_supply_horizontal_or_vertical_split(void) {
  const CameraViewportLayout horizontal = {
      .viewport_count = 2u,
      .viewports = {
          {0.0, 0.0, 640.0, 720.0, 0x03u},
          {640.0, 0.0, 640.0, 720.0, 0x0cu}}};
  const CameraViewportLayout vertical = {
      .viewport_count = 2u,
      .viewports = {
          {0.0, 0.0, 1280.0, 360.0, 0x05u},
          {0.0, 360.0, 1280.0, 360.0, 0x0au}}};
  assert(camera_layout_validate(&horizontal, 1280.0, 720.0, 0x0fu) ==
         CAMERA_LAYOUT_OK);
  assert(camera_layout_validate(&vertical, 1280.0, 720.0, 0x0fu) ==
         CAMERA_LAYOUT_OK);
}

static void test_four_viewport_layout_is_valid_without_being_defaulted(void) {
  const CameraViewportLayout layout = {
      .viewport_count = 4u,
      .viewports = {
          {0.0, 0.0, 640.0, 360.0, 0x01u},
          {640.0, 0.0, 640.0, 360.0, 0x02u},
          {0.0, 360.0, 640.0, 360.0, 0x04u},
          {640.0, 360.0, 640.0, 360.0, 0x08u}}};
  assert(camera_layout_validate(&layout, 1280.0, 720.0, 0x0fu) ==
         CAMERA_LAYOUT_OK);
}

static void test_touching_edges_are_not_overlaps(void) {
  const CameraViewportLayout layout = {
      .viewport_count = 2u,
      .viewports = {
          {0.0, 0.0, 640.0, 720.0, 0x01u},
          {640.0, 0.0, 640.0, 720.0, 0x02u}}};
  assert(camera_layout_validate(&layout, 1280.0, 720.0, 0x03u) ==
         CAMERA_LAYOUT_OK);
}

static void test_rejects_overlap_and_out_of_bounds(void) {
  CameraViewportLayout layout = {
      .viewport_count = 2u,
      .viewports = {
          {0.0, 0.0, 700.0, 720.0, 0x01u},
          {640.0, 0.0, 640.0, 720.0, 0x02u}}};
  assert(camera_layout_validate(&layout, 1280.0, 720.0, 0x03u) ==
         CAMERA_LAYOUT_ERROR_OVERLAPPING_VIEWPORTS);
  layout.viewports[1].x = 700.0;
  layout.viewports[1].width = 700.0;
  assert(camera_layout_validate(&layout, 1280.0, 720.0, 0x03u) ==
         CAMERA_LAYOUT_ERROR_INVALID_RECT);
}

static void test_rejects_duplicate_and_missing_player_assignments(void) {
  CameraViewportLayout layout = {
      .viewport_count = 2u,
      .viewports = {
          {0.0, 0.0, 640.0, 720.0, 0x03u},
          {640.0, 0.0, 640.0, 720.0, 0x02u}}};
  assert(camera_layout_validate(&layout, 1280.0, 720.0, 0x03u) ==
         CAMERA_LAYOUT_ERROR_DUPLICATE_PLAYER);
  layout.viewports[1].player_mask = 0x04u;
  assert(camera_layout_validate(&layout, 1280.0, 720.0, 0x07u) ==
         CAMERA_LAYOUT_ERROR_MISSING_PLAYER);
}

static void test_rejects_invalid_masks_counts_and_numbers(void) {
  CameraViewportLayout layout = {
      .viewport_count = 1u,
      .viewports = {{0.0, 0.0, 1280.0, 720.0, 0x10u}}};
  assert(camera_layout_validate(&layout, 1280.0, 720.0, 0x01u) ==
         CAMERA_LAYOUT_ERROR_INVALID_PLAYER_MASK);
  layout.viewports[0].player_mask = 0x01u;
  layout.viewport_count = 5u;
  assert(camera_layout_validate(&layout, 1280.0, 720.0, 0x01u) ==
         CAMERA_LAYOUT_ERROR_INVALID_VIEWPORT_COUNT);
  layout.viewport_count = 1u;
  layout.viewports[0].x = NAN;
  assert(camera_layout_validate(&layout, 1280.0, 720.0, 0x01u) ==
         CAMERA_LAYOUT_ERROR_INVALID_RECT);
  assert(camera_layout_validate(&layout, INFINITY, 720.0, 0x01u) ==
         CAMERA_LAYOUT_ERROR_INVALID_SCREEN);
}


static void test_rejects_unexpected_player_assignments(void) {
  const CameraViewportLayout layout = {
      .viewport_count = 1u,
      .viewports = {{0.0, 0.0, 1280.0, 720.0, 0x03u}}};
  assert(camera_layout_validate(&layout, 1280.0, 720.0, 0x01u) ==
         CAMERA_LAYOUT_ERROR_UNEXPECTED_PLAYER);
}

static void test_null_and_empty_requirements_fail_closed(void) {
  const CameraViewportLayout layout = {
      .viewport_count = 1u,
      .viewports = {{0.0, 0.0, 1280.0, 720.0, 0x01u}}};
  assert(camera_layout_validate(NULL, 1280.0, 720.0, 0x01u) ==
         CAMERA_LAYOUT_ERROR_NULL_ARGUMENT);
  assert(camera_layout_validate(&layout, 1280.0, 720.0, 0u) ==
         CAMERA_LAYOUT_ERROR_INVALID_PLAYER_MASK);
}

int main(void) {
  test_shared_viewport_can_cover_all_four_players();
  test_caller_can_supply_horizontal_or_vertical_split();
  test_four_viewport_layout_is_valid_without_being_defaulted();
  test_touching_edges_are_not_overlaps();
  test_rejects_overlap_and_out_of_bounds();
  test_rejects_duplicate_and_missing_player_assignments();
  test_rejects_invalid_masks_counts_and_numbers();
  test_null_and_empty_requirements_fail_closed();
  test_rejects_unexpected_player_assignments();
  puts("Four Survivors camera layout validation: 9/9 tests passed");
  return 0;
}
