#include "enemy_spawn_select.h"

EnemySpawnSelection enemy_spawn_select_nearest(
    const EnemySpawnPlace *places, size_t place_count,
    const PlayerProximityCandidate players[PLAYER_MANAGER_CAPACITY],
    uint64_t near_threshold) {
  EnemySpawnSelection result = {
      UINT16_MAX, PLAYER_PROXIMITY_NONE, UINT64_MAX, false, false};
  if (places == NULL || players == NULL || near_threshold == 0u) return result;

  for (size_t i = 0; i < place_count; ++i) {
    if (!places[i].ready) continue;
    const PlayerProximityResult nearest = player_proximity_nearest_chebyshev(
        places[i].x, places[i].y, players, false, PLAYER_PROXIMITY_NONE);
    if (!nearest.found) continue;
    if (!result.found || nearest.distance < result.distance) {
      result.place_index = places[i].index;
      result.nearest_player = nearest.player;
      result.distance = nearest.distance;
      result.found = true;
    }
  }
  result.starts = result.found && result.distance < near_threshold;
  return result;
}
