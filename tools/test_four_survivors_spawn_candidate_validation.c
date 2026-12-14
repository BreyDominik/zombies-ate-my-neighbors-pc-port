#include "spawn_candidate_validation.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
  if (!(condition)) { \
    fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #condition); \
    return false; \
  } \
} while (0)

static void setup_open_map(Wram *w, PlayerRuntimeRegistry *registry) {
  memset(w, 0, sizeof *w);
  player_runtime_registry_init(registry);
  const uint16_t row_bytes = 352;
  const uint16_t rows = 104;
  wram_w16(w, W_TILEMAP_ROW_BYTES, row_bytes);
  wram_w16(w, W_TILEMAP_ROWS, rows);
  wram_w16(w, W_TILE_ATTRS, 0x6000);
  wram_w8(w, W_TILE_ATTRS + 2, 0);
  for (uint16_t row = 0; row < rows; ++row)
    wram_w16(w, W_TILE_ROW_BASE + row * 2u, (uint16_t)(row * row_bytes));
}

static void set_actor(Wram *w, size_t slot, uint16_t flags,
                      uint16_t collide_id, uint16_t x, uint16_t y) {
  const uint16_t record =
      (uint16_t)(W_ACTOR_SLOTS + slot * ACTOR_SLOT_STRIDE);
  wram_w16(w, record + ACTOR_FLAGS, flags);
  wram_w16(w, record + ACTOR_COLLIDE_ID, collide_id);
  wram_w16(w, record + ACTOR_X, x);
  wram_w16(w, record + ACTOR_Y, y);
}

static bool validates_terrain_and_actor_clearance_as_separate_gates(void) {
  Wram w;
  PlayerRuntimeRegistry registry;
  PlayerSpawnCandidate candidates[] = {
      {100, 100, false, false, true},
      {300, 300, false, false, true},
      {500, 500, false, false, true}};
  PlayerSpawnCandidateValidationStats stats;
  setup_open_map(&w, &registry);
  set_actor(&w, 0, ACTOR_ACTIVE, 0x20, 110, 100);
  CHECK(player_spawn_validate_candidates(
      &w, &registry, candidates, 3, 8, 8, &stats));
  CHECK(stats.candidate_count == 3u && stats.map_valid_count == 3u);
  CHECK(stats.actor_clear_count == 2u && stats.actor_blocked_count == 1u);
  CHECK(candidates[0].map_valid && !candidates[0].actors_clear);
  CHECK(candidates[1].map_valid && candidates[1].actors_clear);
  CHECK(candidates[2].map_valid && candidates[2].actors_clear);
  CHECK(candidates[0].hazard_free && candidates[1].hazard_free &&
        candidates[2].hazard_free);
  PlayerSpawnPlan plan =
      player_spawn_plan_supplemental(NULL, 0, candidates, 3, 1);
  CHECK(plan.found && plan.p3_candidate_index == 1 &&
        plan.p4_candidate_index == 2);
  return true;
}

static bool rejects_solid_terrain_without_marking_actor_clear(void) {
  Wram w;
  PlayerRuntimeRegistry registry;
  PlayerSpawnCandidate candidates[] = {
      {100, 100, true, true, true}};
  PlayerSpawnCandidateValidationStats stats;
  setup_open_map(&w, &registry);
  wram_w16(&w, 0x6000, 1);
  CHECK(player_spawn_validate_candidates(
      &w, &registry, candidates, 1, 8, 8, &stats));
  CHECK(!candidates[0].map_valid && !candidates[0].actors_clear);
  CHECK(stats.terrain_rejected_count == 1u &&
        stats.map_valid_count == 0u && stats.actor_clear_count == 0u);
  return true;
}

static bool excludes_legacy_player_records_from_dynamic_blockers(void) {
  Wram w;
  PlayerRuntimeRegistry registry;
  PlayerSpawnCandidate candidates[] = {
      {100, 100, false, false, true}};
  PlayerSpawnCandidateValidationStats stats;
  setup_open_map(&w, &registry);
  const uint16_t player_record = W_ACTOR_SLOTS;
  wram_w16(&w, W_PLAYER_A_RECORD, player_record);
  set_actor(&w, 0, ACTOR_ACTIVE, 0x05, 100, 100);
  CHECK(player_spawn_validate_candidates(
      &w, &registry, candidates, 1, 8, 8, &stats));
  CHECK(candidates[0].map_valid && candidates[0].actors_clear);
  CHECK(stats.actor_snapshot.ignored_player_records == 1u);
  return true;
}

static bool preserves_external_scripted_hazard_gate(void) {
  Wram w;
  PlayerRuntimeRegistry registry;
  PlayerSpawnCandidate candidates[] = {
      {100, 100, false, false, false}};
  PlayerSpawnCandidateValidationStats stats;
  setup_open_map(&w, &registry);
  CHECK(player_spawn_validate_candidates(
      &w, &registry, candidates, 1, 8, 8, &stats));
  CHECK(candidates[0].map_valid && candidates[0].actors_clear);
  CHECK(!candidates[0].hazard_free);
  CHECK(!player_spawn_plan_supplemental(
      NULL, 0, candidates, 1, 0).found);
  return true;
}

static bool fails_closed_for_invalid_arguments(void) {
  Wram w;
  PlayerRuntimeRegistry registry;
  PlayerSpawnCandidate candidates[] = {
      {100, 100, true, true, true}};
  PlayerSpawnCandidateValidationStats stats;
  setup_open_map(&w, &registry);
  CHECK(!player_spawn_validate_candidates(
      NULL, &registry, candidates, 1, 8, 8, &stats));
  CHECK(!candidates[0].map_valid && !candidates[0].actors_clear);
  candidates[0].map_valid = true;
  candidates[0].actors_clear = true;
  CHECK(!player_spawn_validate_candidates(
      &w, &registry, candidates, 1, 8, 8, NULL));
  CHECK(!candidates[0].map_valid && !candidates[0].actors_clear);
  CHECK(!player_spawn_validate_candidates(
      &w, &registry, NULL, 1, 8, 8, &stats));
  CHECK(player_spawn_validate_candidates(
      &w, &registry, NULL, 0, 8, 8, &stats));
  CHECK(stats.candidate_count == 0u);
  return true;
}

int main(void) {
  const struct { const char *name; bool (*run)(void); } tests[] = {
      {"validates_terrain_and_actor_clearance_as_separate_gates", validates_terrain_and_actor_clearance_as_separate_gates},
      {"rejects_solid_terrain_without_marking_actor_clear", rejects_solid_terrain_without_marking_actor_clear},
      {"excludes_legacy_player_records_from_dynamic_blockers", excludes_legacy_player_records_from_dynamic_blockers},
      {"preserves_external_scripted_hazard_gate", preserves_external_scripted_hazard_gate},
      {"fails_closed_for_invalid_arguments", fails_closed_for_invalid_arguments},
  };
  unsigned passed = 0;
  for (size_t i = 0; i < sizeof tests / sizeof tests[0]; ++i) {
    if (!tests[i].run()) {
      fprintf(stderr, "FAILED: %s\n", tests[i].name);
      return 1;
    }
    ++passed;
  }
  printf("spawn candidate validation: %u/%zu tests passed\n", passed,
         sizeof tests / sizeof tests[0]);
  return 0;
}
