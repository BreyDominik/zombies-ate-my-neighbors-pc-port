#include "target_select.h"

static uint64_t saturating_add(uint64_t a, uint64_t b) {
  return UINT64_MAX - a < b ? UINT64_MAX : a + b;
}

static uint64_t magnitude_i64(int64_t value) {
  return value < 0 ? (uint64_t)(-value) : (uint64_t)value;
}

static uint64_t manhattan_distance(int32_t ax, int32_t ay,
                         int32_t bx, int32_t by) {
  const uint64_t dx = magnitude_i64((int64_t)ax - (int64_t)bx);
  const uint64_t dy = magnitude_i64((int64_t)ay - (int64_t)by);
  return saturating_add(dx, dy);
}

static bool eligible(const PlayerTargetCandidate *candidate, size_t index) {
  return candidate->id == (PlayerId)index && candidate->active &&
         candidate->alive && candidate->targetable;
}

PlayerTargetResult player_target_select(
    int32_t origin_x, int32_t origin_y,
    const PlayerTargetCandidate candidates[PLAYER_MANAGER_CAPACITY],
    PlayerId current_target, uint64_t switch_margin) {
  PlayerTargetResult result = {PLAYER_TARGET_NONE, UINT64_MAX, false};
  uint64_t best_distance = UINT64_MAX;
  PlayerId best_id = PLAYER_TARGET_NONE;
  const PlayerTargetCandidate *current = NULL;
  uint64_t current_distance = UINT64_MAX;

  if (candidates == NULL) return result;

  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    const PlayerTargetCandidate *candidate = &candidates[i];
    if (!eligible(candidate, i)) continue;

    const uint64_t candidate_distance =
        manhattan_distance(origin_x, origin_y, candidate->x, candidate->y);
    if (candidate->id == current_target) {
      current = candidate;
      current_distance = candidate_distance;
    }
    if (best_id == PLAYER_TARGET_NONE || candidate_distance < best_distance) {
      best_id = candidate->id;
      best_distance = candidate_distance;
    }
  }

  if (best_id == PLAYER_TARGET_NONE) return result;

  if (current != NULL && best_id != current_target) {
    const uint64_t challenger_with_margin =
        saturating_add(best_distance, switch_margin);
    if (challenger_with_margin >= current_distance) {
      result.target = current_target;
      result.distance = current_distance;
      result.found = true;
      return result;
    }
  }

  result.target = best_id;
  result.distance_squared = best_distance;
  result.found = true;
  return result;
}
