#include "enemy_spawn_select.h"

#include <assert.h>
#include <stdio.h>

static PlayerProximityCandidate player(PlayerId id, int32_t x, int32_t y,
                                       bool present) {
  PlayerProximityCandidate value = {id, x, y, present};
  return value;
}

static void test_nearest_ready_place_uses_all_players(void) {
  const PlayerProximityCandidate players[PLAYER_MANAGER_CAPACITY] = {
      player(PLAYER_ID_P1, 0, 0, true),
      player(PLAYER_ID_P2, 0, 0, false),
      player(PLAYER_ID_P3, 0, 0, false),
      player(PLAYER_ID_P4, 1000, 0, true)};
  const EnemySpawnPlace places[] = {
      {3, 300, 0, true}, {7, 800, 0, true}, {9, 1300, 0, true}};
  const EnemySpawnSelection result =
      enemy_spawn_select_nearest(places, 3, players, 256);
  assert(result.found && result.starts);
  assert(result.place_index == 7);
  assert(result.nearest_player == PLAYER_ID_P4);
  assert(result.distance == 200);
}

static void test_resting_places_are_ignored(void) {
  const PlayerProximityCandidate players[PLAYER_MANAGER_CAPACITY] = {
      player(PLAYER_ID_P1, 0, 0, true),
      player(PLAYER_ID_P2, 0, 0, false),
      player(PLAYER_ID_P3, 0, 0, false),
      player(PLAYER_ID_P4, 0, 0, false)};
  const EnemySpawnPlace places[] = {
      {2, 1, 0, false}, {5, 80, 0, true}};
  const EnemySpawnSelection result =
      enemy_spawn_select_nearest(places, 2, players, 256);
  assert(result.found && result.starts);
  assert(result.place_index == 5 && result.distance == 80);
}

static void test_threshold_is_strict(void) {
  const PlayerProximityCandidate players[PLAYER_MANAGER_CAPACITY] = {
      player(PLAYER_ID_P1, 0, 0, true),
      player(PLAYER_ID_P2, 0, 0, false),
      player(PLAYER_ID_P3, 0, 0, false),
      player(PLAYER_ID_P4, 0, 0, false)};
  const EnemySpawnPlace at_limit[] = {{4, 256, 0, true}};
  const EnemySpawnPlace below_limit[] = {{6, 255, 0, true}};
  const EnemySpawnSelection far =
      enemy_spawn_select_nearest(at_limit, 1, players, 256);
  const EnemySpawnSelection near =
      enemy_spawn_select_nearest(below_limit, 1, players, 256);
  assert(far.found && !far.starts && far.distance == 256);
  assert(near.found && near.starts && near.distance == 255);
}

static void test_equal_distances_keep_first_ready_place(void) {
  const PlayerProximityCandidate players[PLAYER_MANAGER_CAPACITY] = {
      player(PLAYER_ID_P1, 0, 0, true),
      player(PLAYER_ID_P2, 0, 0, false),
      player(PLAYER_ID_P3, 0, 0, false),
      player(PLAYER_ID_P4, 0, 0, false)};
  const EnemySpawnPlace places[] = {
      {8, 20, 0, true}, {2, 0, 20, true}};
  const EnemySpawnSelection result =
      enemy_spawn_select_nearest(places, 2, players, 256);
  assert(result.found && result.starts);
  assert(result.place_index == 8);
  assert(result.distance == 20);
}

static void test_no_present_players_or_ready_places_fails_closed(void) {
  const PlayerProximityCandidate players[PLAYER_MANAGER_CAPACITY] = {
      player(PLAYER_ID_P1, 0, 0, false),
      player(PLAYER_ID_P2, 0, 0, false),
      player(PLAYER_ID_P3, 0, 0, false),
      player(PLAYER_ID_P4, 0, 0, false)};
  const EnemySpawnPlace places[] = {{1, 0, 0, true}, {2, 1, 1, false}};
  const EnemySpawnSelection result =
      enemy_spawn_select_nearest(places, 2, players, 256);
  assert(!result.found && !result.starts);
  assert(result.place_index == UINT16_MAX);
  assert(!enemy_spawn_select_nearest(NULL, 2, players, 256).found);
  assert(!enemy_spawn_select_nearest(places, 2, NULL, 256).found);
  assert(!enemy_spawn_select_nearest(places, 2, players, 0).found);
}

int main(void) {
  test_nearest_ready_place_uses_all_players();
  test_resting_places_are_ignored();
  test_threshold_is_strict();
  test_equal_distances_keep_first_ready_place();
  test_no_present_players_or_ready_places_fails_closed();
  puts("Four Survivors enemy spawn selection: 5/5 tests passed");
  return 0;
}
