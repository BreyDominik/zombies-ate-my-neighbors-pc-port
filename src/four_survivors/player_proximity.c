#include "player_proximity.h"

static uint64_t magnitude_i64(int64_t value) {
  return value < 0 ? (uint64_t)(-value) : (uint64_t)value;
}

static uint64_t axis_distance(int32_t a, int32_t b) {
  return magnitude_i64((int64_t)a - (int64_t)b);
}

static uint64_t manhattan_distance(int32_t ax, int32_t ay,
                                   int32_t bx, int32_t by) {
  return axis_distance(ax, bx) + axis_distance(ay, by);
}

static bool candidate_eligible(const PlayerProximityCandidate *candidate,
                                size_t index, bool exclude_player,
                                PlayerId excluded) {
  return candidate->id == (PlayerId)index && candidate->present &&
         (!exclude_player || candidate->id != excluded);
}

PlayerProximityResult player_proximity_nearest_chebyshev(
    int32_t origin_x, int32_t origin_y,
    const PlayerProximityCandidate candidates[PLAYER_MANAGER_CAPACITY],
    bool exclude_player, PlayerId excluded) {
  PlayerProximityResult result = {PLAYER_PROXIMITY_NONE, UINT64_MAX, false};
  if (candidates == NULL) return result;

  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    const PlayerProximityCandidate *candidate = &candidates[i];
    if (!candidate_eligible(candidate, i, exclude_player, excluded)) continue;
    const uint64_t dx = axis_distance(origin_x, candidate->x);
    const uint64_t dy = axis_distance(origin_y, candidate->y);
    const uint64_t distance = dx > dy ? dx : dy;
    if (!result.found || distance < result.distance) {
      result.player = candidate->id;
      result.distance = distance;
      result.found = true;
    }
  }
  return result;
}

static uint16_t axis_distance_u16(uint16_t a, uint16_t b) {
  const uint16_t difference = (uint16_t)(a - b);
  return (difference & 0x8000u) != 0u
             ? (uint16_t)(~difference + 1u)
             : difference;
}

PlayerProximityResult player_proximity_nearest_chebyshev_u16(
    uint16_t origin_x, uint16_t origin_y,
    const PlayerProximityCandidate candidates[PLAYER_MANAGER_CAPACITY],
    bool exclude_player, PlayerId excluded) {
  PlayerProximityResult result = {PLAYER_PROXIMITY_NONE, UINT64_MAX, false};
  if (candidates == NULL) return result;

  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    const PlayerProximityCandidate *candidate = &candidates[i];
    if (!candidate_eligible(candidate, i, exclude_player, excluded) ||
        candidate->x < 0 || candidate->x > UINT16_MAX ||
        candidate->y < 0 || candidate->y > UINT16_MAX)
      continue;
    const uint16_t dx = axis_distance_u16(origin_x, (uint16_t)candidate->x);
    const uint16_t dy = axis_distance_u16(origin_y, (uint16_t)candidate->y);
    const uint16_t distance = dx > dy ? dx : dy;
    if (!result.found || distance < result.distance) {
      result.player = candidate->id;
      result.distance = distance;
      result.found = true;
    }
  }
  return result;
}

PlayerProximityResult player_proximity_nearest_within_axis_span(
    int32_t origin_x, int32_t origin_y,
    const PlayerProximityCandidate candidates[PLAYER_MANAGER_CAPACITY],
    bool exclude_player, PlayerId excluded, uint64_t axis_span) {
  PlayerProximityResult result = {PLAYER_PROXIMITY_NONE, UINT64_MAX, false};
  if (candidates == NULL || axis_span == 0u) return result;

  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    const PlayerProximityCandidate *candidate = &candidates[i];
    if (!candidate_eligible(candidate, i, exclude_player, excluded)) continue;
    const uint64_t dx = axis_distance(origin_x, candidate->x);
    const uint64_t dy = axis_distance(origin_y, candidate->y);
    if (dx >= axis_span || dy >= axis_span) continue;
    const uint64_t distance = dx > dy ? dx : dy;
    if (!result.found || distance < result.distance) {
      result.player = candidate->id;
      result.distance = distance;
      result.found = true;
    }
  }
  return result;
}


PlayerProximityResult player_proximity_nearest_within_axis_span_u16(
    uint16_t origin_x, uint16_t origin_y,
    const PlayerProximityCandidate candidates[PLAYER_MANAGER_CAPACITY],
    bool exclude_player, PlayerId excluded, uint16_t axis_span) {
  PlayerProximityResult result = {PLAYER_PROXIMITY_NONE, UINT64_MAX, false};
  if (candidates == NULL || axis_span == 0u) return result;

  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    const PlayerProximityCandidate *candidate = &candidates[i];
    if (!candidate_eligible(candidate, i, exclude_player, excluded) ||
        candidate->x < 0 || candidate->x > UINT16_MAX ||
        candidate->y < 0 || candidate->y > UINT16_MAX)
      continue;
    const uint16_t dx = axis_distance_u16(origin_x, (uint16_t)candidate->x);
    const uint16_t dy = axis_distance_u16(origin_y, (uint16_t)candidate->y);
    if (dx >= axis_span || dy >= axis_span) continue;
    const uint16_t distance = dx > dy ? dx : dy;
    if (!result.found || distance < result.distance) {
      result.player = candidate->id;
      result.distance = distance;
      result.found = true;
    }
  }
  return result;
}

static uint16_t manhattan_distance_u16(uint16_t ax, uint16_t ay,
                                       uint16_t bx, uint16_t by) {
  return (uint16_t)(axis_distance_u16(ax, bx) + axis_distance_u16(ay, by));
}

bool player_tether_step_closes_u16(uint16_t current_x, uint16_t current_y,
                                   uint16_t proposed_x, uint16_t proposed_y,
                                   uint16_t anchor_x, uint16_t anchor_y) {
  const uint16_t current =
      manhattan_distance_u16(current_x, current_y, anchor_x, anchor_y);
  const uint16_t proposed =
      manhattan_distance_u16(proposed_x, proposed_y, anchor_x, anchor_y);
  return proposed < current;
}

bool player_tether_step_closes(int32_t current_x, int32_t current_y,
                               int32_t proposed_x, int32_t proposed_y,
                               int32_t anchor_x, int32_t anchor_y) {
  const uint64_t current =
      manhattan_distance(current_x, current_y, anchor_x, anchor_y);
  const uint64_t proposed =
      manhattan_distance(proposed_x, proposed_y, anchor_x, anchor_y);
  return proposed < current;
}

bool player_proximity_any_above(
    int32_t world_y,
    const PlayerProximityCandidate candidates[PLAYER_MANAGER_CAPACITY]) {
  if (candidates == NULL) return false;
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    if (candidate_eligible(&candidates[i], i, false, PLAYER_PROXIMITY_NONE) &&
        candidates[i].y < world_y)
      return true;
  }
  return false;
}
