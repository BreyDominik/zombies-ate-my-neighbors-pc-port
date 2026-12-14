#include "spawn_terrain.h"

PlayerSpawnTerrainResult player_spawn_validate_terrain(
    const Wram *wram, int32_t x, int32_t y,
    PlayerSpawnTerrainValidation *validation) {
  if (wram == NULL || validation == NULL)
    return PLAYER_SPAWN_TERRAIN_ERROR_NULL_ARGUMENT;

  *validation = (PlayerSpawnTerrainValidation){0};
  if (x < 0 || x > UINT16_MAX || y < 0 || y > UINT16_MAX) {
    validation->out_of_bounds = true;
    return PLAYER_SPAWN_TERRAIN_ERROR_COORDINATE_RANGE;
  }

  BoundsRegs bounds;
  terrain_out_of_bounds((Wram *)wram, (uint16_t)x, (uint16_t)y, &bounds);
  validation->bounds_exit = bounds.exit;
  if (bounds.c) {
    validation->out_of_bounds = true;
    return PLAYER_SPAWN_TERRAIN_OK;
  }

  TerrainRegs terrain;
  terrain_blocked((Wram *)wram, (uint16_t)x, (uint16_t)y, &terrain);
  validation->terrain_blocked = terrain.blocked;
  validation->terrain_probes = terrain.probes;
  validation->map_valid = !terrain.blocked;
  return PLAYER_SPAWN_TERRAIN_OK;
}
