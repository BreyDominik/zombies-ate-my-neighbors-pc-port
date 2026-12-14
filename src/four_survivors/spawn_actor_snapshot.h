#ifndef ZAMN_FOUR_SURVIVORS_SPAWN_ACTOR_SNAPSHOT_H
#define ZAMN_FOUR_SURVIVORS_SPAWN_ACTOR_SNAPSHOT_H

#include "runtime_binding.h"
#include "spawn_clearance.h"
#include "port/oam.h"
#include "port/wram.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PLAYER_SPAWN_ACTOR_CAPACITY ACTOR_SLOT_COUNT

typedef struct {
  size_t obstacle_count;
  size_t active_slots;
  size_t ignored_noncolliding;
  size_t ignored_screen_space;
  size_t ignored_player_records;
} PlayerSpawnActorSnapshotStats;

/*
 * Collect conservative blockers from all 32 actor slots, not just the
 * camera-culled visible-actor array. Any active, world-space record with a
 * nonzero collision ID is considered blocking. Legacy A/B player records and
 * all registry-bound player/weapon records are excluded because player
 * separation is handled by the spawn planner.
 *
 * The caller supplies a conservative radius in world-space units. This does
 * not detect non-colliding scripted hazards or triggers.
 */
bool player_spawn_actor_snapshot_build(
    const Wram *wram, const PlayerRuntimeRegistry *registry,
    uint32_t obstacle_radius, PlayerSpawnObstacle out[PLAYER_SPAWN_ACTOR_CAPACITY],
    PlayerSpawnActorSnapshotStats *stats);

#ifdef __cplusplus
}
#endif

#endif
