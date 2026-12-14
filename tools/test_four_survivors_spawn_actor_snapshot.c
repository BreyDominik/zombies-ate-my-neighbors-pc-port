#include "spawn_actor_snapshot.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
  if (!(condition)) { \
    fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #condition); \
    return false; \
  } \
} while (0)

static uint16_t record_at(size_t slot) {
  return (uint16_t)(W_ACTOR_SLOTS + slot * ACTOR_SLOT_STRIDE);
}

static void set_actor(Wram *w, size_t slot, uint16_t flags,
                      uint16_t collide_id, uint16_t x, uint16_t y) {
  const uint16_t record = record_at(slot);
  wram_w16(w, record + ACTOR_FLAGS, flags);
  wram_w16(w, record + ACTOR_COLLIDE_ID, collide_id);
  wram_w16(w, record + ACTOR_X, x);
  wram_w16(w, record + ACTOR_Y, y);
}

static void setup(Wram *w, PlayerRuntimeRegistry *registry) {
  memset(w, 0, sizeof *w);
  player_runtime_registry_init(registry);
}

static bool collects_all_active_world_colliders_not_only_visible_records(void) {
  Wram w;
  PlayerRuntimeRegistry registry;
  PlayerSpawnObstacle obstacles[PLAYER_SPAWN_ACTOR_CAPACITY];
  PlayerSpawnActorSnapshotStats stats;
  setup(&w, &registry);
  set_actor(&w, 0, ACTOR_ACTIVE | ACTOR_DRAW, 0x20, 100, 200);
  set_actor(&w, 31, ACTOR_ACTIVE, 0x40, 900, 700);
  /* The visible-actor list is deliberately empty; the collector scans slots. */
  wram_w16(&w, W_VISIBLE_ACTOR_COUNT, 0);
  CHECK(player_spawn_actor_snapshot_build(
      &w, &registry, 12, obstacles, &stats));
  CHECK(stats.obstacle_count == 2u && stats.active_slots == 2u);
  CHECK(obstacles[0].x == 100 && obstacles[0].y == 200 &&
        obstacles[0].radius == 12 && obstacles[0].blocks_spawn);
  CHECK(obstacles[1].x == 900 && obstacles[1].y == 700 &&
        obstacles[1].radius == 12 && obstacles[1].blocks_spawn);
  return true;
}

static bool excludes_inactive_noncolliding_and_screen_space_records(void) {
  Wram w;
  PlayerRuntimeRegistry registry;
  PlayerSpawnObstacle obstacles[PLAYER_SPAWN_ACTOR_CAPACITY];
  PlayerSpawnActorSnapshotStats stats;
  setup(&w, &registry);
  set_actor(&w, 0, ACTOR_DRAW, 0x20, 100, 100);
  set_actor(&w, 1, ACTOR_ACTIVE, 0, 200, 200);
  set_actor(&w, 2, ACTOR_ACTIVE | ACTOR_SCREEN_SPACE, 0x20, 300, 300);
  CHECK(player_spawn_actor_snapshot_build(
      &w, &registry, 8, obstacles, &stats));
  CHECK(stats.obstacle_count == 0u && stats.active_slots == 2u);
  CHECK(stats.ignored_noncolliding == 1u &&
        stats.ignored_screen_space == 1u);
  return true;
}

static bool excludes_legacy_players_and_registry_bound_player_weapon_records(void) {
  Wram w;
  PlayerRuntimeRegistry registry;
  PlayerSpawnObstacle obstacles[PLAYER_SPAWN_ACTOR_CAPACITY];
  PlayerSpawnActorSnapshotStats stats;
  setup(&w, &registry);
  const uint16_t p1 = record_at(0), p2 = record_at(1);
  const uint16_t p3 = record_at(2), p3_weapon = record_at(3);
  wram_w16(&w, W_PLAYER_A_RECORD, p1);
  wram_w16(&w, W_PLAYER_B_RECORD, p2);
  CHECK(player_runtime_registry_bind(&registry, PLAYER_ID_P3, 4, 0x2200,
                                     p3, p3_weapon) ==
        PLAYER_RUNTIME_BINDING_OK);
  set_actor(&w, 0, ACTOR_ACTIVE, 0x05, 100, 100);
  set_actor(&w, 1, ACTOR_ACTIVE, 0x06, 200, 200);
  set_actor(&w, 2, ACTOR_ACTIVE, 0x05, 300, 300);
  set_actor(&w, 3, ACTOR_ACTIVE, 0x40, 400, 400);
  set_actor(&w, 4, ACTOR_ACTIVE, 0x20, 500, 500);
  CHECK(player_spawn_actor_snapshot_build(
      &w, &registry, 8, obstacles, &stats));
  CHECK(stats.obstacle_count == 1u &&
        stats.ignored_player_records == 4u);
  CHECK(obstacles[0].x == 500 && obstacles[0].y == 500);
  return true;
}

static bool conservatively_includes_unknown_nonzero_collision_ids(void) {
  Wram w;
  PlayerRuntimeRegistry registry;
  PlayerSpawnObstacle obstacles[PLAYER_SPAWN_ACTOR_CAPACITY];
  PlayerSpawnActorSnapshotStats stats;
  setup(&w, &registry);
  set_actor(&w, 7, ACTOR_ACTIVE, 0x7777, 321, 654);
  CHECK(player_spawn_actor_snapshot_build(
      &w, &registry, 16, obstacles, &stats));
  CHECK(stats.obstacle_count == 1u);
  CHECK(obstacles[0].x == 321 && obstacles[0].y == 654);
  return true;
}

static bool rejects_null_arguments_and_clears_outputs(void) {
  Wram w;
  PlayerRuntimeRegistry registry;
  PlayerSpawnObstacle obstacles[PLAYER_SPAWN_ACTOR_CAPACITY];
  PlayerSpawnActorSnapshotStats stats;
  setup(&w, &registry);
  memset(obstacles, 0x7f, sizeof obstacles);
  CHECK(!player_spawn_actor_snapshot_build(
      NULL, &registry, 8, obstacles, &stats));
  CHECK(!player_spawn_actor_snapshot_build(
      &w, NULL, 8, obstacles, &stats));
  CHECK(!player_spawn_actor_snapshot_build(
      &w, &registry, 8, NULL, &stats));
  CHECK(!player_spawn_actor_snapshot_build(
      &w, &registry, 8, obstacles, NULL));
  CHECK(player_spawn_actor_snapshot_build(
      &w, &registry, 8, obstacles, &stats));
  CHECK(stats.obstacle_count == 0u && obstacles[0].active == false);
  return true;
}

int main(void) {
  const struct { const char *name; bool (*run)(void); } tests[] = {
      {"collects_all_active_world_colliders_not_only_visible_records", collects_all_active_world_colliders_not_only_visible_records},
      {"excludes_inactive_noncolliding_and_screen_space_records", excludes_inactive_noncolliding_and_screen_space_records},
      {"excludes_legacy_players_and_registry_bound_player_weapon_records", excludes_legacy_players_and_registry_bound_player_weapon_records},
      {"conservatively_includes_unknown_nonzero_collision_ids", conservatively_includes_unknown_nonzero_collision_ids},
      {"rejects_null_arguments_and_clears_outputs", rejects_null_arguments_and_clears_outputs},
  };
  unsigned passed = 0;
  for (size_t i = 0; i < sizeof tests / sizeof tests[0]; ++i) {
    if (!tests[i].run()) {
      fprintf(stderr, "FAILED: %s\n", tests[i].name);
      return 1;
    }
    ++passed;
  }
  printf("spawn actor snapshot: %u/%zu tests passed\n", passed,
         sizeof tests / sizeof tests[0]);
  return 0;
}
