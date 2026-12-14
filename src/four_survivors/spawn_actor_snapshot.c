#include "spawn_actor_snapshot.h"

#include <string.h>

static bool is_player_record(const Wram *wram,
                             const PlayerRuntimeRegistry *registry,
                             uint16_t record) {
  if (record == wram_r16(wram, W_PLAYER_A_RECORD) ||
      record == wram_r16(wram, W_PLAYER_B_RECORD))
    return true;
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    const PlayerRuntimeBinding *binding =
        player_runtime_registry_get(registry, (PlayerId)i);
    if (binding != NULL &&
        (binding->actor_record == record || binding->weapon_record == record))
      return true;
  }
  return false;
}

bool player_spawn_actor_snapshot_build(
    const Wram *wram, const PlayerRuntimeRegistry *registry,
    uint32_t obstacle_radius, PlayerSpawnObstacle out[PLAYER_SPAWN_ACTOR_CAPACITY],
    PlayerSpawnActorSnapshotStats *stats) {
  if (wram == NULL || registry == NULL || out == NULL || stats == NULL)
    return false;

  memset(out, 0, sizeof(PlayerSpawnObstacle) * PLAYER_SPAWN_ACTOR_CAPACITY);
  *stats = (PlayerSpawnActorSnapshotStats){0};

  for (size_t i = 0; i < ACTOR_SLOT_COUNT; ++i) {
    const uint16_t record =
        (uint16_t)(W_ACTOR_SLOTS + i * ACTOR_SLOT_STRIDE);
    const uint16_t flags = wram_r16(wram, (uint32_t)record + ACTOR_FLAGS);
    if ((flags & ACTOR_ACTIVE) == 0) continue;
    ++stats->active_slots;

    if (is_player_record(wram, registry, record)) {
      ++stats->ignored_player_records;
      continue;
    }
    if ((flags & ACTOR_SCREEN_SPACE) != 0) {
      ++stats->ignored_screen_space;
      continue;
    }
    if (wram_r16(wram, (uint32_t)record + ACTOR_COLLIDE_ID) == 0) {
      ++stats->ignored_noncolliding;
      continue;
    }

    PlayerSpawnObstacle *obstacle = &out[stats->obstacle_count++];
    obstacle->x = wram_r16(wram, (uint32_t)record + ACTOR_X);
    obstacle->y = wram_r16(wram, (uint32_t)record + ACTOR_Y);
    obstacle->radius = obstacle_radius;
    obstacle->active = true;
    obstacle->blocks_spawn = true;
  }
  return true;
}
