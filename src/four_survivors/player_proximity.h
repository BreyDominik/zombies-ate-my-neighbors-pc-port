#ifndef ZAMN_FOUR_SURVIVORS_PLAYER_PROXIMITY_H
#define ZAMN_FOUR_SURVIVORS_PLAYER_PROXIMITY_H

#include "player_manager.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PLAYER_PROXIMITY_NONE ((PlayerId)PLAYER_MANAGER_CAPACITY)

typedef struct {
  PlayerId id;
  int32_t x;
  int32_t y;
  bool present;
} PlayerProximityCandidate;

typedef struct {
  PlayerId player;
  uint64_t distance;
  bool found;
} PlayerProximityResult;

/*
 * Find the nearest present player by Chebyshev distance max(|dx|, |dy|).
 * This matches the legacy nearest_player_dist() metric. Ties resolve P1-P4.
 */
PlayerProximityResult player_proximity_nearest_chebyshev(
    int32_t origin_x, int32_t origin_y,
    const PlayerProximityCandidate candidates[PLAYER_MANAGER_CAPACITY],
    bool exclude_player, PlayerId excluded);

/*
 * Exact 16-bit modular absolute-distance variant used by the original SNES
 * nearest_player_dist() routine. Candidate coordinates outside uint16 range
 * are ignored. This preserves its subtraction/negation behavior.
 */
PlayerProximityResult player_proximity_nearest_chebyshev_u16(
    uint16_t origin_x, uint16_t origin_y,
    const PlayerProximityCandidate candidates[PLAYER_MANAGER_CAPACITY],
    bool exclude_player, PlayerId excluded);

/*
 * Find the nearest present player whose absolute X and Y gaps are each
 * strictly less than axis_span. This matches partner_near()'s two-axis gate.
 */
PlayerProximityResult player_proximity_nearest_within_axis_span(
    int32_t origin_x, int32_t origin_y,
    const PlayerProximityCandidate candidates[PLAYER_MANAGER_CAPACITY],
    bool exclude_player, PlayerId excluded, uint64_t axis_span);

/* True when any present player is strictly above the supplied world Y. */
bool player_proximity_any_above(
    int32_t world_y,
    const PlayerProximityCandidate candidates[PLAYER_MANAGER_CAPACITY]);

/*
 * The legacy tether permits a proposed step only when it strictly reduces
 * Manhattan distance to the caller-selected anchor. Anchor selection and the
 * distance threshold remain caller policy.
 */
bool player_tether_step_closes(int32_t current_x, int32_t current_y,
                               int32_t proposed_x, int32_t proposed_y,
                               int32_t anchor_x, int32_t anchor_y);

#ifdef __cplusplus
}
#endif

#endif
