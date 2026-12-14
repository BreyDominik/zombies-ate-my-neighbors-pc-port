#include "camera_group.h"

#include <limits.h>
#include <stdio.h>

#define CHECK(condition) do { \
  if (!(condition)) { \
    fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #condition); \
    return false; \
  } \
} while (0)

static void setup(CameraPlayerPoint p[PLAYER_MANAGER_CAPACITY]) {
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    p[i].id = (PlayerId)i;
    p[i].x = 0;
    p[i].y = 0;
    p[i].active = false;
  }
}

static bool computes_two_player_midpoint_and_bounds(void) {
  CameraPlayerPoint p[PLAYER_MANAGER_CAPACITY];
  setup(p);
  p[0] = (CameraPlayerPoint){PLAYER_ID_P1, 10, 20, true};
  p[1] = (CameraPlayerPoint){PLAYER_ID_P2, 30, 60, true};
  CameraGroupBounds b = camera_group_bounds_compute(p);
  CHECK(b.found && b.player_count == 2);
  CHECK(b.min_x == 10 && b.max_x == 30 && b.span_x == 20);
  CHECK(b.min_y == 20 && b.max_y == 60 && b.span_y == 40);
  CHECK(b.center_x == 20 && b.center_y == 40);
  return true;
}

static bool computes_four_player_group_bounds(void) {
  CameraPlayerPoint p[PLAYER_MANAGER_CAPACITY];
  setup(p);
  p[0] = (CameraPlayerPoint){PLAYER_ID_P1, -20, 5, true};
  p[1] = (CameraPlayerPoint){PLAYER_ID_P2, 40, 15, true};
  p[2] = (CameraPlayerPoint){PLAYER_ID_P3, 10, -25, true};
  p[3] = (CameraPlayerPoint){PLAYER_ID_P4, 0, 35, true};
  CameraGroupBounds b = camera_group_bounds_compute(p);
  CHECK(b.found && b.player_count == 4);
  CHECK(b.min_x == -20 && b.max_x == 40 && b.span_x == 60);
  CHECK(b.min_y == -25 && b.max_y == 35 && b.span_y == 60);
  CHECK(b.center_x == 10 && b.center_y == 5);
  return true;
}

static bool ignores_inactive_and_misindexed_entries(void) {
  CameraPlayerPoint p[PLAYER_MANAGER_CAPACITY];
  setup(p);
  p[0] = (CameraPlayerPoint){PLAYER_ID_P1, 10, 10, true};
  p[1] = (CameraPlayerPoint){PLAYER_ID_P3, 100, 100, true};
  p[2] = (CameraPlayerPoint){PLAYER_ID_P3, -10, -10, false};
  CameraGroupBounds b = camera_group_bounds_compute(p);
  CHECK(b.found && b.player_count == 1);
  CHECK(b.center_x == 10 && b.center_y == 10);
  return true;
}

static bool handles_negative_odd_midpoints_deterministically(void) {
  CameraPlayerPoint p[PLAYER_MANAGER_CAPACITY];
  setup(p);
  p[0] = (CameraPlayerPoint){PLAYER_ID_P1, -5, -7, true};
  p[1] = (CameraPlayerPoint){PLAYER_ID_P2, 2, 4, true};
  CameraGroupBounds b = camera_group_bounds_compute(p);
  CHECK(b.found && b.center_x == -2 && b.center_y == -2);
  return true;
}

static bool handles_extreme_coordinate_ranges_without_overflow(void) {
  CameraPlayerPoint p[PLAYER_MANAGER_CAPACITY];
  setup(p);
  p[0] = (CameraPlayerPoint){PLAYER_ID_P1, INT32_MIN, INT32_MIN, true};
  p[3] = (CameraPlayerPoint){PLAYER_ID_P4, INT32_MAX, INT32_MAX, true};
  CameraGroupBounds b = camera_group_bounds_compute(p);
  CHECK(b.found && b.span_x == UINT32_MAX && b.span_y == UINT32_MAX);
  CHECK(b.center_x == -1 && b.center_y == -1);
  return true;
}

static bool returns_not_found_for_empty_or_null_group(void) {
  CameraPlayerPoint p[PLAYER_MANAGER_CAPACITY];
  setup(p);
  CameraGroupBounds empty = camera_group_bounds_compute(p);
  CameraGroupBounds null_group = camera_group_bounds_compute(NULL);
  CHECK(!empty.found && empty.player_count == 0);
  CHECK(!null_group.found && null_group.player_count == 0);
  return true;
}

static bool a_single_player_has_zero_span_and_own_center(void) {
  CameraPlayerPoint p[PLAYER_MANAGER_CAPACITY];
  setup(p);
  p[2] = (CameraPlayerPoint){PLAYER_ID_P3, 123, -456, true};
  CameraGroupBounds b = camera_group_bounds_compute(p);
  CHECK(b.found && b.player_count == 1);
  CHECK(b.span_x == 0 && b.span_y == 0);
  CHECK(b.center_x == 123 && b.center_y == -456);
  return true;
}

static bool computes_viewport_normalized_fit_metric(void) {
  CameraPlayerPoint p[PLAYER_MANAGER_CAPACITY];
  setup(p);
  p[0] = (CameraPlayerPoint){PLAYER_ID_P1, 0, 0, true};
  p[1] = (CameraPlayerPoint){PLAYER_ID_P2, 100, 50, true};
  CameraGroupBounds b = camera_group_bounds_compute(p);
  double metric = -1.0;
  CHECK(camera_group_fit_metric(&b, 200.0, 100.0, 0.0, 0.0,
                                &metric));
  CHECK(metric == 0.5);
  return true;
}

static bool fit_metric_accounts_for_symmetric_world_padding(void) {
  CameraPlayerPoint p[PLAYER_MANAGER_CAPACITY];
  setup(p);
  p[0] = (CameraPlayerPoint){PLAYER_ID_P1, 0, 0, true};
  p[1] = (CameraPlayerPoint){PLAYER_ID_P2, 100, 50, true};
  CameraGroupBounds b = camera_group_bounds_compute(p);
  double metric = 0.0;
  CHECK(camera_group_fit_metric(&b, 100.0, 100.0, 10.0, 20.0,
                                &metric));
  CHECK(metric == 1.0);
  return true;
}

static bool fit_metric_exceeds_one_when_group_does_not_fit(void) {
  CameraPlayerPoint p[PLAYER_MANAGER_CAPACITY];
  setup(p);
  p[0] = (CameraPlayerPoint){PLAYER_ID_P1, 0, 0, true};
  p[3] = (CameraPlayerPoint){PLAYER_ID_P4, 400, 300, true};
  CameraGroupBounds b = camera_group_bounds_compute(p);
  double metric = 0.0;
  CHECK(camera_group_fit_metric(&b, 200.0, 100.0, 0.0, 0.0,
                                &metric));
  CHECK(metric == 3.0);
  return true;
}

static bool rejects_invalid_viewports_padding_and_empty_bounds(void) {
  CameraPlayerPoint p[PLAYER_MANAGER_CAPACITY];
  setup(p);
  CameraGroupBounds empty = camera_group_bounds_compute(p);
  double metric = 0.0;
  CHECK(!camera_group_fit_metric(&empty, 100.0, 100.0, 0.0, 0.0,
                                 &metric));
  p[0] = (CameraPlayerPoint){PLAYER_ID_P1, 0, 0, true};
  CameraGroupBounds b = camera_group_bounds_compute(p);
  CHECK(!camera_group_fit_metric(&b, 0.0, 100.0, 0.0, 0.0, &metric));
  CHECK(!camera_group_fit_metric(&b, 100.0, -1.0, 0.0, 0.0, &metric));
  CHECK(!camera_group_fit_metric(&b, 100.0, 100.0, -1.0, 0.0, &metric));
  CHECK(!camera_group_fit_metric(&b, 100.0, 100.0, 0.0, -1.0, &metric));
  CHECK(!camera_group_fit_metric(&b, 100.0, 100.0, 0.0, 0.0, NULL));
  return true;
}

int main(void) {
  const struct { const char *name; bool (*run)(void); } tests[] = {
      {"computes_two_player_midpoint_and_bounds", computes_two_player_midpoint_and_bounds},
      {"computes_four_player_group_bounds", computes_four_player_group_bounds},
      {"ignores_inactive_and_misindexed_entries", ignores_inactive_and_misindexed_entries},
      {"handles_negative_odd_midpoints_deterministically", handles_negative_odd_midpoints_deterministically},
      {"handles_extreme_coordinate_ranges_without_overflow", handles_extreme_coordinate_ranges_without_overflow},
      {"returns_not_found_for_empty_or_null_group", returns_not_found_for_empty_or_null_group},
      {"a_single_player_has_zero_span_and_own_center", a_single_player_has_zero_span_and_own_center},
      {"computes_viewport_normalized_fit_metric", computes_viewport_normalized_fit_metric},
      {"fit_metric_accounts_for_symmetric_world_padding", fit_metric_accounts_for_symmetric_world_padding},
      {"fit_metric_exceeds_one_when_group_does_not_fit", fit_metric_exceeds_one_when_group_does_not_fit},
      {"rejects_invalid_viewports_padding_and_empty_bounds", rejects_invalid_viewports_padding_and_empty_bounds},
  };
  unsigned passed = 0;
  for (size_t i = 0; i < sizeof tests / sizeof tests[0]; ++i) {
    if (!tests[i].run()) {
      fprintf(stderr, "FAILED: %s\n", tests[i].name);
      return 1;
    }
    ++passed;
  }
  printf("camera group bounds: %u/%zu tests passed\n", passed,
         sizeof tests / sizeof tests[0]);
  return 0;
}
