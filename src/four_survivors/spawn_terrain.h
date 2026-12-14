#ifndef ZAMN_FOUR_SURVIVORS_SPAWN_TERRAIN_H
#define ZAMN_FOUR_SURVIVORS_SPAWN_TERRAIN_H

#include "spawn_plan.h"
#include "port/terrain.h"
#include "port/wram.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  bool map_valid;
  bool out_of_bounds;
  bool terrain_blocked;
  BoundsExit bounds_exit;
  int terrain_probes;
} PlayerSpawnTerrainValidation;

typedef enum {
  PLAYER_SPAWN_TERRAIN_OK = 0,
  PLAYER_SPAWN_TERRAIN_ERROR_NULL_ARGUMENT,
  PLAYER_SPAWN_TERRAIN_ERROR_COORDINATE_RANGE
} PlayerSpawnTerrainResult;

/*
 * Validate the legacy player's 3x2 terrain footprint and map bounds at a
 * candidate point. On success, map_valid means in-bounds and not blocked by
 * the player's solid-terrain bit. Dynamic actor/hazard clearance is NOT tested;
 * callers must independently establish that before setting hazard_free=true.
 */
PlayerSpawnTerrainResult player_spawn_validate_terrain(
    const Wram *wram, int32_t x, int32_t y,
    PlayerSpawnTerrainValidation *validation);

#ifdef __cplusplus
}
#endif

#endif
