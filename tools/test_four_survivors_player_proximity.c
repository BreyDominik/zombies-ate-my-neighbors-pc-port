#include "player_proximity.h"

#include <assert.h>
#include <limits.h>
#include <stdio.h>

static PlayerProximityCandidate candidate(PlayerId id, int32_t x, int32_t y,
                                          bool present) {
  PlayerProximityCandidate value = {id, x, y, present};
  return value;
}

static void test_nearest_uses_chebyshev_not_manhattan(void) {
  PlayerProximityCandidate players[PLAYER_MANAGER_CAPACITY] = {
      candidate(PLAYER_ID_P1, 10, 10, true),
      candidate(PLAYER_ID_P2, 12, 0, true),
      candidate(PLAYER_ID_P3, 0, 0, false),
      candidate(PLAYER_ID_P4, 0, 0, false)};
  const PlayerProximityResult result =
      player_proximity_nearest_chebyshev(0, 0, players, false, PLAYER_ID_P1);
  assert(result.found && result.player == PLAYER_ID_P1);
  assert(result.distance == 10u);
}

static void test_absent_and_excluded_players_are_ignored(void) {
  PlayerProximityCandidate players[PLAYER_MANAGER_CAPACITY] = {
      candidate(PLAYER_ID_P1, 1, 1, true),
      candidate(PLAYER_ID_P2, 2, 2, false),
      candidate(PLAYER_ID_P3, 3, 3, true),
      candidate(PLAYER_ID_P4, 4, 4, false)};
  const PlayerProximityResult result =
      player_proximity_nearest_chebyshev(0, 0, players, true, PLAYER_ID_P1);
  assert(result.found && result.player == PLAYER_ID_P3);
  assert(result.distance == 3u);
}

static void test_ties_resolve_in_stable_player_order(void) {
  PlayerProximityCandidate players[PLAYER_MANAGER_CAPACITY] = {
      candidate(PLAYER_ID_P1, -5, 0, true),
      candidate(PLAYER_ID_P2, 5, 0, true),
      candidate(PLAYER_ID_P3, 0, 0, false),
      candidate(PLAYER_ID_P4, 0, 0, false)};
  const PlayerProximityResult result =
      player_proximity_nearest_chebyshev(0, 0, players, false, PLAYER_ID_P4);
  assert(result.found && result.player == PLAYER_ID_P1);
  assert(result.distance == 5u);
}

static void test_axis_span_is_strict_on_both_axes(void) {
  PlayerProximityCandidate players[PLAYER_MANAGER_CAPACITY] = {
      candidate(PLAYER_ID_P1, 9, 9, true),
      candidate(PLAYER_ID_P2, 10, 0, true),
      candidate(PLAYER_ID_P3, 0, 10, true),
      candidate(PLAYER_ID_P4, 0, 0, false)};
  const PlayerProximityResult result =
      player_proximity_nearest_within_axis_span(
          0, 0, players, false, PLAYER_ID_P4, 10u);
  assert(result.found && result.player == PLAYER_ID_P1);
  assert(result.distance == 9u);
}

static void test_axis_span_returns_nearest_eligible_partner(void) {
  PlayerProximityCandidate players[PLAYER_MANAGER_CAPACITY] = {
      candidate(PLAYER_ID_P1, 0, 0, false),
      candidate(PLAYER_ID_P2, 20, 2, true),
      candidate(PLAYER_ID_P3, 4, 3, true),
      candidate(PLAYER_ID_P4, 7, 7, true)};
  const PlayerProximityResult result =
      player_proximity_nearest_within_axis_span(
          0, 0, players, false, PLAYER_ID_P1, 8u);
  assert(result.found && result.player == PLAYER_ID_P3);
  assert(result.distance == 4u);
}

static void test_any_above_uses_strict_vertical_comparison(void) {
  PlayerProximityCandidate players[PLAYER_MANAGER_CAPACITY] = {
      candidate(PLAYER_ID_P1, 0, 99, true),
      candidate(PLAYER_ID_P2, 0, 100, true),
      candidate(PLAYER_ID_P3, 0, 101, true),
      candidate(PLAYER_ID_P4, 0, 0, false)};
  assert(player_proximity_any_above(100, players));
  players[0].present = false;
  assert(!player_proximity_any_above(100, players));
  assert(!player_proximity_any_above(99, players));
  assert(!player_proximity_any_above(0, NULL));
}

static void test_u16_chebyshev_preserves_legacy_modular_absolute_distance(void) {
  PlayerProximityCandidate players[PLAYER_MANAGER_CAPACITY] = {
      candidate(PLAYER_ID_P1, 65535, 0, true),
      candidate(PLAYER_ID_P2, 32768, 0, true),
      candidate(PLAYER_ID_P3, -1, 0, true),
      candidate(PLAYER_ID_P4, 0, 0, false)};
  const PlayerProximityResult wrapped =
      player_proximity_nearest_chebyshev_u16(0, 0, players, false,
                                             PLAYER_ID_P4);
  assert(wrapped.found && wrapped.player == PLAYER_ID_P1);
  assert(wrapped.distance == 1u);
  players[0].present = false;
  const PlayerProximityResult half_range =
      player_proximity_nearest_chebyshev_u16(0, 0, players, false,
                                             PLAYER_ID_P4);
  assert(half_range.found && half_range.player == PLAYER_ID_P2);
  assert(half_range.distance == 32768u);
}


static void test_u16_axis_span_preserves_legacy_world_wrap(void) {
  PlayerProximityCandidate players[PLAYER_MANAGER_CAPACITY] = {
      candidate(PLAYER_ID_P1, 65530, 0, true),
      candidate(PLAYER_ID_P2, 4, 0, true),
      candidate(PLAYER_ID_P3, 0, 0, false),
      candidate(PLAYER_ID_P4, 0, 0, false)};
  const PlayerProximityResult modular =
      player_proximity_nearest_within_axis_span_u16(
          65530u, 0u, players, true, PLAYER_ID_P1, 0x80u);
  assert(modular.found && modular.player == PLAYER_ID_P2);
  assert(modular.distance == 10u);
  const PlayerProximityResult mathematical_result =
      player_proximity_nearest_within_axis_span(
          65530, 0, players, true, PLAYER_ID_P1, 0x80u);
  assert(!mathematical_result.found);
}

static void test_u16_tether_preserves_modular_and_wrapping_sum(void) {
  assert(player_tether_step_closes_u16(65530u, 0u, 0u, 0u, 4u, 0u));
  assert(!player_tether_step_closes_u16(65530u, 0u, 65520u, 0u, 4u, 0u));
  /* The legacy 16-bit Manhattan sum wraps 32768 + 32768 to zero. */
  assert(!player_tether_step_closes_u16(0u, 0u, 1u, 1u,
                                        32768u, 32768u));
}

static void test_tether_requires_strict_manhattan_closure(void) {
  assert(player_tether_step_closes(0, 0, 4, 0, 10, 0));
  assert(!player_tether_step_closes(0, 0, 0, 0, 10, 0));
  assert(!player_tether_step_closes(0, 0, -1, 0, 10, 0));
  assert(!player_tether_step_closes(0, 0, 5, 5, 10, 0));
}

static void test_extreme_coordinates_do_not_overflow(void) {
  PlayerProximityCandidate players[PLAYER_MANAGER_CAPACITY] = {
      candidate(PLAYER_ID_P1, INT32_MIN, INT32_MIN, true),
      candidate(PLAYER_ID_P2, INT32_MAX, INT32_MAX, true),
      candidate(PLAYER_ID_P3, 0, 0, false),
      candidate(PLAYER_ID_P4, 0, 0, false)};
  const PlayerProximityResult result =
      player_proximity_nearest_chebyshev(INT32_MAX, INT32_MAX, players,
                                         false, PLAYER_ID_P1);
  assert(result.found && result.player == PLAYER_ID_P2);
  assert(result.distance == 0u);
  assert(player_tether_step_closes(INT32_MIN, INT32_MIN, INT32_MAX,
                                   INT32_MAX, 0, 0));
}

static void test_null_candidates_and_zero_span_fail_closed(void) {
  const PlayerProximityResult none =
      player_proximity_nearest_chebyshev(0, 0, NULL, false, PLAYER_ID_P1);
  assert(!none.found && none.player == PLAYER_PROXIMITY_NONE);
  assert(!player_proximity_nearest_within_axis_span(
              0, 0, NULL, false, PLAYER_ID_P1, 10u).found);
  PlayerProximityCandidate players[PLAYER_MANAGER_CAPACITY] = {
      candidate(PLAYER_ID_P1, 0, 0, true),
      candidate(PLAYER_ID_P2, 0, 0, false),
      candidate(PLAYER_ID_P3, 0, 0, false),
      candidate(PLAYER_ID_P4, 0, 0, false)};
  assert(!player_proximity_nearest_within_axis_span(
              0, 0, players, false, PLAYER_ID_P1, 0u).found);
}

int main(void) {
  test_nearest_uses_chebyshev_not_manhattan();
  test_absent_and_excluded_players_are_ignored();
  test_ties_resolve_in_stable_player_order();
  test_axis_span_is_strict_on_both_axes();
  test_axis_span_returns_nearest_eligible_partner();
  test_any_above_uses_strict_vertical_comparison();
  test_u16_chebyshev_preserves_legacy_modular_absolute_distance();
  test_u16_axis_span_preserves_legacy_world_wrap();
  test_u16_tether_preserves_modular_and_wrapping_sum();
  test_tether_requires_strict_manhattan_closure();
  test_extreme_coordinates_do_not_overflow();
  test_null_candidates_and_zero_span_fail_closed();
  puts("Four Survivors player proximity: 12/12 tests passed");
  return 0;
}
