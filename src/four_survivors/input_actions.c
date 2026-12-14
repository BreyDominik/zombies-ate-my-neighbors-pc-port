#include "input_actions.h"

#include <stddef.h>
#include <string.h>

static bool player_valid(PlayerId player) {
  return (unsigned)player < PLAYER_MANAGER_CAPACITY;
}

void player_action_dispatcher_init(PlayerActionDispatcher *dispatcher) {
  if (dispatcher == NULL) return;
  memset(dispatcher, 0, sizeof *dispatcher);
}

void player_action_dispatcher_begin_frame(PlayerActionDispatcher *dispatcher) {
  if (dispatcher == NULL) return;
  memset(dispatcher->pressed_actions, 0, sizeof dispatcher->pressed_actions);
}

uint32_t player_action_dispatcher_get_pressed(
    const PlayerActionDispatcher *dispatcher, PlayerId player) {
  if (dispatcher == NULL || !player_valid(player)) return 0u;
  return dispatcher->pressed_actions[player];
}

void player_action_dispatcher_clear_player(PlayerActionDispatcher *dispatcher,
                                           PlayerId player) {
  if (dispatcher == NULL || !player_valid(player)) return;
  dispatcher->previous_actions[player] = 0;
  dispatcher->pressed_actions[player] = 0;
}

PlayerActionDispatchResult player_action_dispatch(
    PlayerActionDispatcher *dispatcher, SelectionCycleQueue *selection,
    PlayerId player, uint32_t current_actions, uint32_t *pressed_actions) {
  if (dispatcher == NULL || selection == NULL || pressed_actions == NULL)
    return PLAYER_ACTION_DISPATCH_ERROR_NULL_ARGUMENT;
  if (!player_valid(player))
    return PLAYER_ACTION_DISPATCH_ERROR_INVALID_PLAYER;

  const uint32_t pressed =
      current_actions & ~dispatcher->previous_actions[player];

  if ((pressed & PLAYER_ACTION_CYCLE_WEAPON) != 0u &&
      selection_cycle_request(selection, player, SELECTION_CYCLE_WEAPON, 1) !=
          SELECTION_CYCLE_OK)
    return PLAYER_ACTION_DISPATCH_ERROR_SELECTION_QUEUE;

  if ((pressed & PLAYER_ACTION_CYCLE_ITEM) != 0u &&
      selection_cycle_request(selection, player, SELECTION_CYCLE_ITEM, 1) !=
          SELECTION_CYCLE_OK)
    return PLAYER_ACTION_DISPATCH_ERROR_SELECTION_QUEUE;

  dispatcher->previous_actions[player] = current_actions;
  dispatcher->pressed_actions[player] |= pressed;
  *pressed_actions = pressed;
  return PLAYER_ACTION_DISPATCH_OK;
}
