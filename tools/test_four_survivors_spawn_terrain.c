#include "spawn_terrain.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
  if (!(condition)) { \
    fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #condition); \
    return false; \
  } \
} while (0)

static void setup_open_map(Wram *w) {
  memset(w, 0, sizeof *w);
  const uint16_t row_bytes = 352;
  const uint16_t rows = 104;
  wram_w16(w, W_TILEMAP_ROW_BYTES, row_bytes);
  wram_w16(w, W_TILEMAP_ROWS, rows);
  wram_w16(w, W_TILE_ATTRS, 0x6000);
  wram_w8(w, W_TILE_ATTRS + 2, 0);
  for (uint16_t row = 0; row < rows; ++row)
    wram_w16(w, W_TILE_ROW_BASE + row * 2u, (uint16_t)(row * row_bytes));
  /* Zero-filled expanded tilemap and zero solid attribute form open terrain. */
}

static bool accepts_open_in_bounds_player_footprint(void) {
  Wram w;
  PlayerSpawnTerrainValidation v;
  setup_open_map(&w);
  CHECK(player_spawn_validate_terrain(&w, 100, 100, &v) ==
        PLAYER_SPAWN_TERRAIN_OK);
  CHECK(v.map_valid && !v.out_of_bounds && !v.terrain_blocked);
  CHECK(v.terrain_probes == TERRAIN_PROBE_COUNT);
  return true;
}

static bool rejects_solid_tile_in_six_tile_footprint(void) {
  Wram w;
  PlayerSpawnTerrainValidation v;
  setup_open_map(&w);
  wram_w16(&w, 0x6000, 1);
  CHECK(player_spawn_validate_terrain(&w, 100, 100, &v) ==
        PLAYER_SPAWN_TERRAIN_OK);
  CHECK(!v.map_valid && v.terrain_blocked && !v.out_of_bounds);
  CHECK(v.terrain_probes == 1);
  return true;
}

static bool rejects_left_top_and_far_map_edges(void) {
  Wram w;
  PlayerSpawnTerrainValidation v;
  setup_open_map(&w);
  CHECK(player_spawn_validate_terrain(&w, 0, 100, &v) ==
        PLAYER_SPAWN_TERRAIN_OK);
  CHECK(v.out_of_bounds && !v.map_valid);
  CHECK(player_spawn_validate_terrain(&w, 100, 0, &v) ==
        PLAYER_SPAWN_TERRAIN_OK);
  CHECK(v.out_of_bounds && !v.map_valid);
  CHECK(player_spawn_validate_terrain(&w, 1400, 100, &v) ==
        PLAYER_SPAWN_TERRAIN_OK);
  CHECK(v.out_of_bounds && !v.map_valid);
  return true;
}

static bool rejects_negative_and_unrepresentable_coordinates(void) {
  Wram w;
  PlayerSpawnTerrainValidation v;
  setup_open_map(&w);
  CHECK(player_spawn_validate_terrain(&w, -1, 100, &v) ==
        PLAYER_SPAWN_TERRAIN_ERROR_COORDINATE_RANGE);
  CHECK(v.out_of_bounds && !v.map_valid);
  CHECK(player_spawn_validate_terrain(&w, 100, 65536, &v) ==
        PLAYER_SPAWN_TERRAIN_ERROR_COORDINATE_RANGE);
  CHECK(v.out_of_bounds && !v.map_valid);
  return true;
}

static bool terrain_clearance_does_not_claim_dynamic_hazard_safety(void) {
  Wram w;
  PlayerSpawnTerrainValidation v;
  setup_open_map(&w);
  CHECK(player_spawn_validate_terrain(&w, 100, 100, &v) ==
        PLAYER_SPAWN_TERRAIN_OK);
  CHECK(v.map_valid);
  /* The planner's separate hazard_free flag remains caller-owned. */
  const PlayerSpawnCandidate candidates[] = {
      {100, 100, v.map_valid, true, false}, {120, 100, true, true, true}};
  PlayerSpawnPlan plan =
      player_spawn_plan_supplemental(NULL, 0, candidates, 2, 0);
  CHECK(!plan.found);
  return true;
}

static bool rejects_null_arguments(void) {
  Wram w;
  PlayerSpawnTerrainValidation v;
  setup_open_map(&w);
  CHECK(player_spawn_validate_terrain(NULL, 100, 100, &v) ==
        PLAYER_SPAWN_TERRAIN_ERROR_NULL_ARGUMENT);
  CHECK(player_spawn_validate_terrain(&w, 100, 100, NULL) ==
        PLAYER_SPAWN_TERRAIN_ERROR_NULL_ARGUMENT);
  return true;
}

int main(void) {
  const struct { const char *name; bool (*run)(void); } tests[] = {
      {"accepts_open_in_bounds_player_footprint", accepts_open_in_bounds_player_footprint},
      {"rejects_solid_tile_in_six_tile_footprint", rejects_solid_tile_in_six_tile_footprint},
      {"rejects_left_top_and_far_map_edges", rejects_left_top_and_far_map_edges},
      {"rejects_negative_and_unrepresentable_coordinates", rejects_negative_and_unrepresentable_coordinates},
      {"terrain_clearance_does_not_claim_dynamic_hazard_safety", terrain_clearance_does_not_claim_dynamic_hazard_safety},
      {"rejects_null_arguments", rejects_null_arguments},
  };
  unsigned passed = 0;
  for (size_t i = 0; i < sizeof tests / sizeof tests[0]; ++i) {
    if (!tests[i].run()) {
      fprintf(stderr, "FAILED: %s\n", tests[i].name);
      return 1;
    }
    ++passed;
  }
  printf("spawn terrain validation: %u/%zu tests passed\n", passed,
         sizeof tests / sizeof tests[0]);
  return 0;
}
