#include "portrait_plan.h"

#include <string.h>

FourSurvivorsPortraitPlanResult four_survivors_portrait_plan_build(
    const FourSurvivorsLobby *lobby,
    const uint16_t tilemap_offsets[PLAYER_MANAGER_CAPACITY],
    const FourSurvivorsPortraitFramePosition
        frame_positions[PLAYER_MANAGER_CAPACITY],
    FourSurvivorsPortraitPlan *plan) {
  if (lobby == NULL || tilemap_offsets == NULL || frame_positions == NULL ||
      plan == NULL)
    return FOUR_SURVIVORS_PORTRAIT_PLAN_ERROR_NULL_ARGUMENT;
  if (!lobby->initialized)
    return FOUR_SURVIVORS_PORTRAIT_PLAN_ERROR_LOBBY_NOT_INITIALIZED;

  FourSurvivorsPortraitPlan next = {0};
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    if ((tilemap_offsets[i] & 1u) != 0)
      return FOUR_SURVIVORS_PORTRAIT_PLAN_ERROR_INVALID_TILEMAP_OFFSET;
    next.joined[i] = lobby->joined[i];
    next.ready[i] = lobby->ready[i];
    next.tilemap_offset[i] = tilemap_offsets[i];
    next.frame_position[i] = frame_positions[i];
    if (!lobby->joined[i]) continue;

    uint16_t character_id = 0;
    const FourSurvivorsLobbyResult selection =
        four_survivors_lobby_get_character(lobby, (PlayerId)i, &character_id);
    if (selection == FOUR_SURVIVORS_LOBBY_ERROR_CHARACTER_NOT_SELECTED)
      continue;
    if (selection != FOUR_SURVIVORS_LOBBY_OK)
      return FOUR_SURVIVORS_PORTRAIT_PLAN_ERROR_CHARACTER_NOT_SELECTED;
    if (character_id == CHARACTER_SELECTION_ORIGINAL_CHARACTER_ID_1)
      next.portrait_x[i] = 0;
    else if (character_id == CHARACTER_SELECTION_ORIGINAL_CHARACTER_ID_2)
      next.portrait_x[i] = 4;
    else
      return FOUR_SURVIVORS_PORTRAIT_PLAN_ERROR_UNSUPPORTED_CHARACTER;
    next.portrait_visible[i] = true;
  }
  *plan = next;
  return FOUR_SURVIVORS_PORTRAIT_PLAN_OK;
}
