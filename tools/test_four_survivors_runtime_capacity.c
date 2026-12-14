#include "runtime_capacity.h"

#include "port/oam.h"
#include "port/thread.h"
#include "port/wram.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
  if (!(condition)) { \
    fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #condition); \
    return false; \
  } \
} while (0)

static void setup(Wram *wram) {
  memset(wram, 0, sizeof *wram);
}

static bool accepts_four_players_at_exact_resource_budget(void) {
  Wram wram;
  PlayerRuntimeCapacitySnapshot snapshot;
  setup(&wram);
  wram_w16(&wram, W_THREAD_COUNT, 14);
  wram_w16(&wram, W_SPAWN_LOAD, 26);
  CHECK(player_runtime_capacity_check(&wram, 4, &snapshot) ==
        PLAYER_RUNTIME_CAPACITY_OK);
  CHECK(snapshot.free_low_thread_slots == 15u);
  CHECK(snapshot.free_actor_records == 32u);
  CHECK(snapshot.projected_thread_count == 18u);
  CHECK(snapshot.projected_actor_records == 8u);
  CHECK(snapshot.projected_spawn_load == 138u);
  return true;
}

static bool rejects_insufficient_low_priority_slots(void) {
  Wram wram;
  PlayerRuntimeCapacitySnapshot snapshot;
  setup(&wram);
  for (size_t slot = 0; slot < 13; ++slot)
    wram_w16(&wram, W_THREAD_WAIT + slot * 2u, THREAD_WAIT_NEW);
  CHECK(player_runtime_capacity_check(&wram, 4, &snapshot) ==
        PLAYER_RUNTIME_CAPACITY_ERROR_LOW_THREAD_SLOTS);
  CHECK(snapshot.free_low_thread_slots == 2u);
  return true;
}

static bool rejects_projected_global_thread_limit(void) {
  Wram wram;
  PlayerRuntimeCapacitySnapshot snapshot;
  setup(&wram);
  wram_w16(&wram, W_THREAD_COUNT, 15);
  CHECK(player_runtime_capacity_check(&wram, 4, &snapshot) ==
        PLAYER_RUNTIME_CAPACITY_ERROR_THREAD_LIMIT);
  CHECK(snapshot.projected_thread_count == 19u);
  return true;
}

static bool rejects_insufficient_actor_records(void) {
  Wram wram;
  PlayerRuntimeCapacitySnapshot snapshot;
  setup(&wram);
  for (size_t slot = 0; slot < 25; ++slot) {
    const uint16_t record =
        (uint16_t)(W_ACTOR_SLOTS + slot * ACTOR_SLOT_STRIDE);
    wram_w16(&wram, (uint32_t)record + ACTOR_FLAGS, ACTOR_ACTIVE);
  }
  CHECK(player_runtime_capacity_check(&wram, 4, &snapshot) ==
        PLAYER_RUNTIME_CAPACITY_ERROR_ACTOR_RECORDS);
  CHECK(snapshot.free_actor_records == 7u);
  CHECK(snapshot.projected_actor_records == 33u);
  return true;
}

static bool rejects_projected_weighted_spawn_limit(void) {
  Wram wram;
  PlayerRuntimeCapacitySnapshot snapshot;
  setup(&wram);
  wram_w16(&wram, W_SPAWN_LOAD, 27);
  CHECK(player_runtime_capacity_check(&wram, 4, &snapshot) ==
        PLAYER_RUNTIME_CAPACITY_ERROR_SPAWN_LOAD);
  CHECK(snapshot.projected_spawn_load == 139u);
  return true;
}

static bool checks_each_resource_boundary_for_one_player(void) {
  Wram wram;
  PlayerRuntimeCapacitySnapshot snapshot;
  setup(&wram);
  wram_w16(&wram, W_THREAD_COUNT, 17);
  wram_w16(&wram, W_SPAWN_LOAD, 110);
  CHECK(player_runtime_capacity_check(&wram, 1, &snapshot) ==
        PLAYER_RUNTIME_CAPACITY_OK);
  CHECK(snapshot.projected_thread_count == 18u);
  CHECK(snapshot.projected_spawn_load == 138u);
  return true;
}

static bool counts_existing_low_threads_and_preserves_wram(void) {
  Wram wram;
  Wram before;
  PlayerRuntimeCapacitySnapshot snapshot;
  setup(&wram);
  for (size_t slot = 0; slot < 3; ++slot)
    wram_w16(&wram, W_THREAD_WAIT + slot * 2u, THREAD_WAIT_NEW);
  wram_w16(&wram, W_THREAD_COUNT, 3);
  wram_w16(&wram, W_SPAWN_LOAD, 84);
  memcpy(&before, &wram, sizeof wram);
  CHECK(player_runtime_capacity_check(&wram, 1, &snapshot) ==
        PLAYER_RUNTIME_CAPACITY_OK);
  CHECK(snapshot.live_low_thread_slots == 3u);
  CHECK(snapshot.free_low_thread_slots == 12u);
  CHECK(snapshot.projected_thread_count == 4u);
  CHECK(snapshot.projected_spawn_load == 112u);
  CHECK(memcmp(&before, &wram, sizeof wram) == 0);
  return true;
}

static bool rejects_invalid_arguments_and_counts(void) {
  Wram wram;
  PlayerRuntimeCapacitySnapshot snapshot;
  setup(&wram);
  CHECK(player_runtime_capacity_check(NULL, 1, &snapshot) ==
        PLAYER_RUNTIME_CAPACITY_ERROR_NULL_ARGUMENT);
  CHECK(player_runtime_capacity_check(&wram, 1, NULL) ==
        PLAYER_RUNTIME_CAPACITY_ERROR_NULL_ARGUMENT);
  CHECK(player_runtime_capacity_check(
            &wram, PLAYER_MANAGER_CAPACITY + 1u, &snapshot) ==
        PLAYER_RUNTIME_CAPACITY_ERROR_INVALID_PLAYER_COUNT);
  CHECK(player_runtime_capacity_check(&wram, 0, &snapshot) ==
        PLAYER_RUNTIME_CAPACITY_OK);
  return true;
}

int main(void) {
  const struct { const char *name; bool (*run)(void); } tests[] = {
      {"accepts_four_players_at_exact_resource_budget", accepts_four_players_at_exact_resource_budget},
      {"rejects_insufficient_low_priority_slots", rejects_insufficient_low_priority_slots},
      {"rejects_projected_global_thread_limit", rejects_projected_global_thread_limit},
      {"rejects_insufficient_actor_records", rejects_insufficient_actor_records},
      {"rejects_projected_weighted_spawn_limit", rejects_projected_weighted_spawn_limit},
      {"checks_each_resource_boundary_for_one_player", checks_each_resource_boundary_for_one_player},
      {"counts_existing_low_threads_and_preserves_wram", counts_existing_low_threads_and_preserves_wram},
      {"rejects_invalid_arguments_and_counts", rejects_invalid_arguments_and_counts},
  };
  unsigned passed = 0;
  for (size_t i = 0; i < sizeof tests / sizeof tests[0]; ++i) {
    if (!tests[i].run()) {
      fprintf(stderr, "FAILED: %s\n", tests[i].name);
      return 1;
    }
    ++passed;
  }
  printf("runtime capacity: %u/%zu tests passed\n", passed,
         sizeof tests / sizeof tests[0]);
  return 0;
}
