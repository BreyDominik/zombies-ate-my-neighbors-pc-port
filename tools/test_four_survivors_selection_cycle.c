#include "selection_cycle.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_four_players_are_independent(void) {
  SelectionCycleQueue q;
  selection_cycle_init(&q);
  assert(selection_cycle_request(&q, PLAYER_ID_P1, SELECTION_CYCLE_WEAPON, 1) == SELECTION_CYCLE_OK);
  assert(selection_cycle_request(&q, PLAYER_ID_P2, SELECTION_CYCLE_WEAPON, -1) == SELECTION_CYCLE_OK);
  assert(selection_cycle_request(&q, PLAYER_ID_P3, SELECTION_CYCLE_WEAPON, 1) == SELECTION_CYCLE_OK);
  assert(selection_cycle_request(&q, PLAYER_ID_P4, SELECTION_CYCLE_WEAPON, -1) == SELECTION_CYCLE_OK);
  assert(selection_cycle_pending(&q, PLAYER_ID_P1, SELECTION_CYCLE_WEAPON) == 1);
  assert(selection_cycle_pending(&q, PLAYER_ID_P2, SELECTION_CYCLE_WEAPON) == -1);
  assert(selection_cycle_pending(&q, PLAYER_ID_P3, SELECTION_CYCLE_WEAPON) == 1);
  assert(selection_cycle_pending(&q, PLAYER_ID_P4, SELECTION_CYCLE_WEAPON) == -1);
}

static void test_channels_and_saturation(void) {
  SelectionCycleQueue q;
  selection_cycle_init(&q);
  for (int i = 0; i < 8; ++i)
    assert(selection_cycle_request(&q, PLAYER_ID_P3, SELECTION_CYCLE_WEAPON, 1) == SELECTION_CYCLE_OK);
  for (int i = 0; i < 5; ++i)
    assert(selection_cycle_request(&q, PLAYER_ID_P3, SELECTION_CYCLE_ITEM, -1) == SELECTION_CYCLE_OK);
  assert(selection_cycle_pending(&q, PLAYER_ID_P3, SELECTION_CYCLE_WEAPON) == 3);
  assert(selection_cycle_pending(&q, PLAYER_ID_P3, SELECTION_CYCLE_ITEM) == -3);
  assert(selection_cycle_pending(&q, PLAYER_ID_P2, SELECTION_CYCLE_WEAPON) == 0);
}

static void test_ttl_expiry_is_per_player(void) {
  SelectionCycleQueue q;
  selection_cycle_init(&q);
  assert(selection_cycle_request(&q, PLAYER_ID_P1, SELECTION_CYCLE_WEAPON, 1) == SELECTION_CYCLE_OK);
  assert(selection_cycle_request(&q, PLAYER_ID_P4, SELECTION_CYCLE_ITEM, -1) == SELECTION_CYCLE_OK);
  for (int i = 0; i < SELECTION_CYCLE_TTL_FRAMES - 1; ++i)
    assert(selection_cycle_age(&q) == SELECTION_CYCLE_OK);
  assert(selection_cycle_pending(&q, PLAYER_ID_P1, SELECTION_CYCLE_WEAPON) == 1);
  assert(selection_cycle_pending(&q, PLAYER_ID_P4, SELECTION_CYCLE_ITEM) == -1);
  assert(selection_cycle_age(&q) == SELECTION_CYCLE_OK);
  assert(selection_cycle_pending(&q, PLAYER_ID_P1, SELECTION_CYCLE_WEAPON) == 0);
  assert(selection_cycle_pending(&q, PLAYER_ID_P4, SELECTION_CYCLE_ITEM) == 0);
}

static void test_request_refreshes_only_its_player_ttl(void) {
  SelectionCycleQueue q;
  selection_cycle_init(&q);
  assert(selection_cycle_request(&q, PLAYER_ID_P1, SELECTION_CYCLE_WEAPON, 1) == SELECTION_CYCLE_OK);
  assert(selection_cycle_request(&q, PLAYER_ID_P2, SELECTION_CYCLE_ITEM, 1) == SELECTION_CYCLE_OK);
  for (int i = 0; i < 5; ++i) selection_cycle_age(&q);
  assert(selection_cycle_request(&q, PLAYER_ID_P1, SELECTION_CYCLE_ITEM, 1) == SELECTION_CYCLE_OK);
  for (int i = 0; i < 7; ++i) selection_cycle_age(&q);
  assert(selection_cycle_pending(&q, PLAYER_ID_P1, SELECTION_CYCLE_WEAPON) == 1);
  assert(selection_cycle_pending(&q, PLAYER_ID_P1, SELECTION_CYCLE_ITEM) == 1);
  assert(selection_cycle_pending(&q, PLAYER_ID_P2, SELECTION_CYCLE_ITEM) == 0);
}

static void test_clear_player_isolated_and_resets_expiry(void) {
  SelectionCycleQueue q;
  selection_cycle_init(&q);
  selection_cycle_request(&q, PLAYER_ID_P1, SELECTION_CYCLE_WEAPON, 1);
  selection_cycle_request(&q, PLAYER_ID_P3, SELECTION_CYCLE_ITEM, -1);
  assert(selection_cycle_clear_player(&q, PLAYER_ID_P1) == SELECTION_CYCLE_OK);
  assert(selection_cycle_pending(&q, PLAYER_ID_P1, SELECTION_CYCLE_WEAPON) == 0);
  assert(selection_cycle_pending(&q, PLAYER_ID_P3, SELECTION_CYCLE_ITEM) == -1);
  for (int i = 0; i < SELECTION_CYCLE_TTL_FRAMES; ++i)
    selection_cycle_age(&q);
  assert(selection_cycle_pending(&q, PLAYER_ID_P3, SELECTION_CYCLE_ITEM) == 0);
  assert(selection_cycle_clear_player(&q, (PlayerId)9) ==
         SELECTION_CYCLE_ERROR_INVALID_PLAYER);
}

static void test_take_consumes_one_step_toward_zero(void) {
  SelectionCycleQueue q;
  selection_cycle_init(&q);
  for (int i = 0; i < 3; ++i)
    selection_cycle_request(&q, PLAYER_ID_P2, SELECTION_CYCLE_WEAPON, -1);
  assert(selection_cycle_take(&q, PLAYER_ID_P2, SELECTION_CYCLE_WEAPON) == -1);
  assert(selection_cycle_take(&q, PLAYER_ID_P2, SELECTION_CYCLE_WEAPON) == -1);
  assert(selection_cycle_take(&q, PLAYER_ID_P2, SELECTION_CYCLE_WEAPON) == -1);
  assert(selection_cycle_take(&q, PLAYER_ID_P2, SELECTION_CYCLE_WEAPON) == 0);
}

static void test_save_restore_and_validation_are_atomic(void) {
  SelectionCycleQueue q;
  int8_t saved[PLAYER_MANAGER_CAPACITY][SELECTION_CYCLE_CHANNEL_COUNT] = {{0}};
  int8_t invalid[PLAYER_MANAGER_CAPACITY][SELECTION_CYCLE_CHANNEL_COUNT] = {{0}};
  selection_cycle_init(&q);
  selection_cycle_request(&q, PLAYER_ID_P3, SELECTION_CYCLE_ITEM, -1);
  selection_cycle_save(&q, saved);
  selection_cycle_init(&q);
  assert(selection_cycle_restore(&q, saved) == SELECTION_CYCLE_OK);
  assert(selection_cycle_pending(&q, PLAYER_ID_P3, SELECTION_CYCLE_ITEM) == -1);
  assert(q.ttl[PLAYER_ID_P3] == 0);
  invalid[PLAYER_ID_P3][SELECTION_CYCLE_ITEM] = 4;
  assert(selection_cycle_restore(&q, invalid) == SELECTION_CYCLE_ERROR_INVALID_SNAPSHOT);
  assert(selection_cycle_pending(&q, PLAYER_ID_P3, SELECTION_CYCLE_ITEM) == -1);
}

static void test_invalid_arguments(void) {
  SelectionCycleQueue q;
  selection_cycle_init(&q);
  assert(selection_cycle_request(NULL, PLAYER_ID_P1, SELECTION_CYCLE_WEAPON, 1) == SELECTION_CYCLE_ERROR_NULL_ARGUMENT);
  assert(selection_cycle_request(&q, (PlayerId)4, SELECTION_CYCLE_WEAPON, 1) == SELECTION_CYCLE_ERROR_INVALID_PLAYER);
  assert(selection_cycle_request(&q, PLAYER_ID_P1, 2, 1) == SELECTION_CYCLE_ERROR_INVALID_CHANNEL);
  assert(selection_cycle_request(&q, PLAYER_ID_P1, SELECTION_CYCLE_WEAPON, 0) == SELECTION_CYCLE_ERROR_INVALID_DIRECTION);
  assert(selection_cycle_age(NULL) == SELECTION_CYCLE_ERROR_NULL_ARGUMENT);
  assert(selection_cycle_restore(&q, NULL) == SELECTION_CYCLE_ERROR_NULL_ARGUMENT);
}

int main(void) {
  test_four_players_are_independent();
  test_channels_and_saturation();
  test_ttl_expiry_is_per_player();
  test_request_refreshes_only_its_player_ttl();
  test_take_consumes_one_step_toward_zero();
  test_clear_player_isolated_and_resets_expiry();
  test_save_restore_and_validation_are_atomic();
  test_invalid_arguments();
  puts("Four Survivors selection cycle: 8/8 tests passed");
  return 0;
}
