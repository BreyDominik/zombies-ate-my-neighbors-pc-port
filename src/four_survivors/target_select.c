#include "target_select.h"

static uint64_t saturating_add(uint64_t a, uint64_t b) {
  return UINT64_MAX - a < b ? UINT64_MAX : a + b;
}

static uint64_t square_i64(int64_t value) {
  const uint64_t magnitude =
      value < 0 ? (uint64_t)(-value) : (uint64_t)value;
  if (magnitude != 0 && magnitude > UINT64_MAX / magnitude)
    return UINT64_MAX;
  return magnitude * magnitude;
}

static uint64_t distance_squared(int32_t ax, int32_t ay,
                                 int32_t bx, int32_t by) {
  const int64_t dx = (int64_t)ax - (int64_t)bx;
  const int64_t dy = (int64_t)ay - (int64_t)by;
  return saturating_add(square_i64(dx), square_i64(dy));
}

static bool eligible(const PlayerTargetCandidate *candidate, size_t index) {
  return candidate->id == (PlayerId)index && candidate->active &&
         candidate->alive && candidate->targetable;
}

PlayerTargetResult player_target_select(
    int32_t origin_x, int32_t origin_y,
    const PlayerTargetCandidate candidates[PLAYER_MANAGER_CAPACITY],
    PlayerId current_target, uint64_t switch_margin_sq) {
  PlayerTargetResult result = {PLAYER_TARGET_NONE, UINT64_MAX, false};
  uint64_t best_distance = UINT64_MAX;
  PlayerId best_id = PLAYER_TARGET_NONE;
  const PlayerTargetCandidate *current = NULL;
  uint64_t current_distance = UINT64_MAX;

  if (candidates == NULL) return result;

  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    const PlayerTargetCandidate *candidate = &candidates[i];
    if (!eligible(candidate, i)) continue;

    const uint64_t distance =
        distance_squared(origin_x, origin_y, candidate->x, candidate->y);
    if (candidate->id == current_target) {
      current = candidate;
      current_distance = distance;
    }
    if (best_id == PLAYER_TARGET_NONE || distance < best_distance) {
      best_id = candidate->id;
      best_distance = distance;
    }
  }

  if (best_id == PLAYER_TARGET_NONE) return result;

  if (current != NULL && best_id != current_target) {
    const uint64_t challenger_with_margin =
        saturating_add(best_distance, switch_margin_sq);
    if (challenger_with_margin >= current_distance) {
      result.target = current_target;
      result.distance_squared = current_distance;
      result.found = true;
      return result;
    }
  }

  result.target = best_id;
  result.distance_squared = best_distance;
  result.found = true;
  return result;
}
