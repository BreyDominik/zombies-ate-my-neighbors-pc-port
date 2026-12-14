#ifndef ZAMN_FOUR_SURVIVORS_PORTRAIT_PLAN_H
#define ZAMN_FOUR_SURVIVORS_PORTRAIT_PLAN_H

#include "lobby.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  uint16_t x;
  uint16_t y;
} FourSurvivorsPortraitFramePosition;

typedef struct {
  bool joined[PLAYER_MANAGER_CAPACITY];
  bool ready[PLAYER_MANAGER_CAPACITY];
  bool portrait_visible[PLAYER_MANAGER_CAPACITY];
  uint16_t portrait_x[PLAYER_MANAGER_CAPACITY];
  uint16_t tilemap_offset[PLAYER_MANAGER_CAPACITY];
  FourSurvivorsPortraitFramePosition frame_position[PLAYER_MANAGER_CAPACITY];
} FourSurvivorsPortraitPlan;

typedef enum {
  FOUR_SURVIVORS_PORTRAIT_PLAN_OK = 0,
  FOUR_SURVIVORS_PORTRAIT_PLAN_ERROR_NULL_ARGUMENT,
  FOUR_SURVIVORS_PORTRAIT_PLAN_ERROR_LOBBY_NOT_INITIALIZED,
  FOUR_SURVIVORS_PORTRAIT_PLAN_ERROR_CHARACTER_NOT_SELECTED,
  FOUR_SURVIVORS_PORTRAIT_PLAN_ERROR_UNSUPPORTED_CHARACTER,
  FOUR_SURVIVORS_PORTRAIT_PLAN_ERROR_INVALID_TILEMAP_OFFSET
} FourSurvivorsPortraitPlanResult;

/*
 * Build a render plan from lobby selections and caller-owned layout data.
 * Original portrait IDs 0 and 2 map to the native copy offsets 0 and 4.
 * Unjoined slots retain their frame position but have no portrait to copy.
 * No ROM, WRAM, rendering or layout coordinates are read or modified.
 */
FourSurvivorsPortraitPlanResult four_survivors_portrait_plan_build(
    const FourSurvivorsLobby *lobby,
    const uint16_t tilemap_offsets[PLAYER_MANAGER_CAPACITY],
    const FourSurvivorsPortraitFramePosition
        frame_positions[PLAYER_MANAGER_CAPACITY],
    FourSurvivorsPortraitPlan *plan);

#ifdef __cplusplus
}
#endif

#endif
