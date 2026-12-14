#include "enemy_spawnlist_adapter.h"

#include "port/thread.h"
#include "port/step.h"
#include "port/oam.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

#define ROM_BANK_SIZE 0x8000u
#define ROM_LIST_BASE 0x9000u
#define ROM_LIST_OFFSET (ROM_LIST_BASE - 0x8000u)
#define TEST_PAGE 0x2000u

static void write_place(uint8_t *rom, uint16_t index, uint8_t rest,
                        uint16_t x, uint16_t y) {
  const size_t at = ROM_LIST_OFFSET + (size_t)index * SPAWNLIST_PLACE_BYTES;
  rom[at] = rest;
  rom[at + SPAWNLIST_PLACE_X] = (uint8_t)x;
  rom[at + SPAWNLIST_PLACE_X + 1u] = (uint8_t)(x >> 8);
  rom[at + SPAWNLIST_PLACE_Y] = (uint8_t)y;
  rom[at + SPAWNLIST_PLACE_Y + 1u] = (uint8_t)(y >> 8);
}

static void setup(Wram *w, FourSurvivorsRuntimeSnapshot *snapshot,
                  uint8_t *rom_bytes, Rom *rom) {
  memset(w, 0, sizeof *w);
  memset(snapshot, 0, sizeof *snapshot);
  memset(rom_bytes, 0, ROM_BANK_SIZE);
  *rom = (Rom){rom_bytes, ROM_BANK_SIZE};
  wram_w16(w, W_SPAWN_LOAD, 0);
  wram_w16(w, W_THREAD_COUNT, 0);
  wram_w16(w, TEST_PAGE + SPAWNLIST_DP_LIST, ROM_LIST_BASE);
  wram_w16(w, TEST_PAGE + SPAWNLIST_DP_PLACE, 0);
  wram_w16(w, TEST_PAGE + SPAWNLIST_DP_NEAREST, 0);
  wram_w16(w, TEST_PAGE + SPAWNLIST_DP_DISTANCE, 0xffffu);
}

static void add_player(FourSurvivorsRuntimeSnapshot *snapshot, PlayerId id,
                       int32_t x, int32_t y) {
  snapshot->players[id].id = id;
  snapshot->players[id].position_valid = true;
  snapshot->players[id].x = x;
  snapshot->players[id].y = y;
}

static void test_four_player_measurement_uses_nearest_of_all_players(void) {
  Wram w;
  FourSurvivorsRuntimeSnapshot snapshot;
  uint8_t rom_bytes[ROM_BANK_SIZE];
  Rom rom;
  SpawnlistLog log;
  setup(&w, &snapshot, rom_bytes, &rom);
  add_player(&snapshot, PLAYER_ID_P1, 0, 0);
  add_player(&snapshot, PLAYER_ID_P4, 1000, 0);
  write_place(rom_bytes, 0, 5, 300, 0);
  write_place(rom_bytes, 1, 7, 800, 0);

  assert(four_survivors_spawnlist_frame_supported(&w, TEST_PAGE, 0x80));
  assert(four_survivors_spawnlist_frame(&w, &rom, TEST_PAGE, 0x80,
                                        &snapshot, &log) == SPAWNLIST_SLEEPS);
  assert(log.measured && log.nearer);
  assert(wram_r16(&w, TEST_PAGE + SPAWNLIST_DP_DISTANCE) == 300u);
  assert(wram_r16(&w, TEST_PAGE + SPAWNLIST_DP_NEAREST) == 0u);
  assert(wram_r16(&w, TEST_PAGE + SPAWNLIST_DP_PLACE) == 1u);

  assert(four_survivors_spawnlist_frame(&w, &rom, TEST_PAGE, 0x80,
                                        &snapshot, &log) == SPAWNLIST_SLEEPS);
  assert(log.measured && log.nearer);
  assert(wram_r16(&w, TEST_PAGE + SPAWNLIST_DP_DISTANCE) == 200u);
  assert(wram_r16(&w, TEST_PAGE + SPAWNLIST_DP_NEAREST) == 1u);
}

static void test_end_of_list_starts_nearest_place_and_sets_rest(void) {
  Wram w;
  FourSurvivorsRuntimeSnapshot snapshot;
  uint8_t rom_bytes[ROM_BANK_SIZE];
  Rom rom;
  SpawnlistLog log;
  setup(&w, &snapshot, rom_bytes, &rom);
  add_player(&snapshot, PLAYER_ID_P4, 1000, 0);
  write_place(rom_bytes, 0, 5, 300, 0);
  write_place(rom_bytes, 1, 7, 800, 0);
  wram_w16(&w, TEST_PAGE + SPAWNLIST_DP_DISTANCE, 200u);
  wram_w16(&w, TEST_PAGE + SPAWNLIST_DP_NEAREST, 1u);
  wram_w16(&w, TEST_PAGE + SPAWNLIST_DP_PLACE, 2u);

  assert(four_survivors_spawnlist_frame(&w, &rom, TEST_PAGE, 0x80,
                                        &snapshot, &log) == SPAWNLIST_STARTS);
  assert(log.place == 1u && log.rest == 7u);
  assert(wram_r8(&w, W_SPAWNLIST_REST + 1u) == 7u);
  assert(wram_r16(&w, TEST_PAGE + SPAWNLIST_DP_DOUBLE) == 2u);
}

static void test_resting_place_counts_down_without_measurement(void) {
  Wram w;
  FourSurvivorsRuntimeSnapshot snapshot;
  uint8_t rom_bytes[ROM_BANK_SIZE];
  Rom rom;
  SpawnlistLog log;
  setup(&w, &snapshot, rom_bytes, &rom);
  add_player(&snapshot, PLAYER_ID_P1, 0, 0);
  write_place(rom_bytes, 0, 5, 20, 0);
  wram_w8(&w, W_SPAWNLIST_REST, 2u);

  assert(four_survivors_spawnlist_frame(&w, &rom, TEST_PAGE, 0x80,
                                        &snapshot, &log) == SPAWNLIST_SLEEPS);
  assert(log.rested && !log.measured);
  assert(wram_r8(&w, W_SPAWNLIST_REST) == 1u);
  assert(wram_r16(&w, TEST_PAGE + SPAWNLIST_DP_PLACE) == 1u);
}

static void test_capacity_gate_is_preserved(void) {
  Wram w;
  FourSurvivorsRuntimeSnapshot snapshot;
  uint8_t rom_bytes[ROM_BANK_SIZE];
  Rom rom;
  SpawnlistLog log;
  setup(&w, &snapshot, rom_bytes, &rom);
  add_player(&snapshot, PLAYER_ID_P1, 0, 0);
  write_place(rom_bytes, 0, 5, 20, 0);
  wram_w16(&w, W_SPAWN_LOAD, SPAWN_LOAD_MAX);

  assert(four_survivors_spawnlist_frame(&w, &rom, TEST_PAGE, 0x80,
                                        &snapshot, &log) == SPAWNLIST_SLEEPS);
  assert(log.held && log.c);
  assert(wram_r16(&w, TEST_PAGE + SPAWNLIST_DP_PLACE) == 0u);
}

static void test_no_present_players_never_selects_a_spawn_place(void) {
  Wram w;
  FourSurvivorsRuntimeSnapshot snapshot;
  uint8_t rom_bytes[ROM_BANK_SIZE];
  Rom rom;
  SpawnlistLog log;
  setup(&w, &snapshot, rom_bytes, &rom);
  write_place(rom_bytes, 0, 5, 20, 0);
  wram_w16(&w, TEST_PAGE + SPAWNLIST_DP_PLACE, 1u);

  assert(four_survivors_spawnlist_frame(&w, &rom, TEST_PAGE, 0x80,
                                        &snapshot, &log) == SPAWNLIST_SLEEPS);
  assert(log.none_near && log.c);
  assert(wram_r16(&w, TEST_PAGE + SPAWNLIST_DP_PLACE) == 0u);
  assert(wram_r16(&w, TEST_PAGE + SPAWNLIST_DP_DISTANCE) == 0xffffu);
}

static void test_four_player_path_does_not_require_legacy_a_b_records(void) {
  Wram w;
  FourSurvivorsRuntimeSnapshot snapshot;
  uint8_t rom_bytes[ROM_BANK_SIZE];
  Rom rom;
  SpawnlistLog log;
  setup(&w, &snapshot, rom_bytes, &rom);
  add_player(&snapshot, PLAYER_ID_P3, 0, 0);
  write_place(rom_bytes, 0, 5, 100, 0);
  assert(wram_r16(&w, W_PLAYER_A_RECORD) == 0u);
  assert(wram_r16(&w, W_PLAYER_B_RECORD) == 0u);
  assert(four_survivors_spawnlist_frame_supported(&w, TEST_PAGE, 0x80));
  assert(four_survivors_spawnlist_frame(&w, &rom, TEST_PAGE, 0x80,
                                        &snapshot, &log) == SPAWNLIST_SLEEPS);
  assert(log.measured && log.nearer);
  assert(wram_r16(&w, TEST_PAGE + SPAWNLIST_DP_DISTANCE) == 100u);
}

static void test_legacy_u16_distance_wrap_is_preserved(void) {
  Wram w;
  FourSurvivorsRuntimeSnapshot snapshot;
  uint8_t rom_bytes[ROM_BANK_SIZE];
  Rom rom;
  SpawnlistLog log;
  setup(&w, &snapshot, rom_bytes, &rom);
  add_player(&snapshot, PLAYER_ID_P3, 65535, 0);
  write_place(rom_bytes, 0, 5, 0, 0);
  assert(four_survivors_spawnlist_frame(&w, &rom, TEST_PAGE, 0x80,
                                        &snapshot, &log) == SPAWNLIST_SLEEPS);
  assert(log.measured && log.nearer);
  assert(wram_r16(&w, TEST_PAGE + SPAWNLIST_DP_DISTANCE) == 1u);
}

static void test_four_player_distance_matches_original_two_player_routine(void) {
  const uint16_t cases[][6] = {
      {0, 0, 100, 200, 400, 500},
      {0, 0, 65535, 0, 32768, 0},
      {100, 100, 90, 90, 110, 110}};
  for (size_t i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
    Wram w;
    FourSurvivorsRuntimeSnapshot snapshot;
    uint8_t rom_bytes[ROM_BANK_SIZE];
    Rom rom;
    SpawnlistLog log;
    setup(&w, &snapshot, rom_bytes, &rom);
    const uint16_t a_record = 0x185e;
    const uint16_t b_record = 0x1872;
    wram_w16(&w, W_PLAYER_A_RECORD, a_record);
    wram_w16(&w, W_PLAYER_B_RECORD, b_record);
    wram_w16(&w, a_record + ACTOR_X, cases[i][2]);
    wram_w16(&w, a_record + ACTOR_Y, cases[i][3]);
    wram_w16(&w, b_record + ACTOR_X, cases[i][4]);
    wram_w16(&w, b_record + ACTOR_Y, cases[i][5]);
    add_player(&snapshot, PLAYER_ID_P1, cases[i][2], cases[i][3]);
    add_player(&snapshot, PLAYER_ID_P2, cases[i][4], cases[i][5]);
    wram_w16(&w, TEST_PAGE + NEAREST_PLAYER_DP_X, cases[i][0]);
    wram_w16(&w, TEST_PAGE + NEAREST_PLAYER_DP_Y, cases[i][1]);
    NearestRegs legacy;
    nearest_player_dist(&w, TEST_PAGE, 0, &legacy);
    write_place(rom_bytes, 0, 5, cases[i][0], cases[i][1]);

    assert(four_survivors_spawnlist_frame(&w, &rom, TEST_PAGE, 0x80,
                                          &snapshot, &log) == SPAWNLIST_SLEEPS);
    assert(log.measured);
    assert(wram_r16(&w, TEST_PAGE + SPAWNLIST_DP_DISTANCE) == legacy.a);
  }
}

static void test_invalid_snapshot_or_list_fails_closed(void) {
  Wram w;
  FourSurvivorsRuntimeSnapshot snapshot;
  uint8_t rom_bytes[ROM_BANK_SIZE];
  Rom rom;
  SpawnlistLog log;
  setup(&w, &snapshot, rom_bytes, &rom);
  assert(!four_survivors_spawnlist_frame_supported(&w, TEST_PAGE, 0x7f));
  assert(four_survivors_spawnlist_frame(&w, &rom, TEST_PAGE, 0x80,
                                        NULL, &log) == SPAWNLIST_SLEEPS);
  wram_w16(&w, TEST_PAGE + SPAWNLIST_DP_PLACE, SPAWNLIST_PLACES_MAX);
  assert(!four_survivors_spawnlist_frame_supported(&w, TEST_PAGE, 0x80));
}

int main(void) {
  test_four_player_measurement_uses_nearest_of_all_players();
  test_end_of_list_starts_nearest_place_and_sets_rest();
  test_resting_place_counts_down_without_measurement();
  test_capacity_gate_is_preserved();
  test_no_present_players_never_selects_a_spawn_place();
  test_four_player_path_does_not_require_legacy_a_b_records();
  test_legacy_u16_distance_wrap_is_preserved();
  test_four_player_distance_matches_original_two_player_routine();
  test_invalid_snapshot_or_list_fails_closed();
  puts("Four Survivors enemy spawnlist adapter: 9/9 tests passed");
  return 0;
}
