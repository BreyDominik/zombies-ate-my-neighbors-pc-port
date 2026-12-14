#ifndef ZAMN_FOUR_SURVIVORS_INPUT_ACTIONS_H
#define ZAMN_FOUR_SURVIVORS_INPUT_ACTIONS_H

#include "player_manager.h"
#include "selection_cycle.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Stable semantic actions, not SDL key/button values or SNES port indices.
 * A backend translates physical controls into these bits.
 */
#define PLAYER_ACTION_CYCLE_WEAPON (UINT32_C(1) << 0)
#define PLAYER_ACTION_CYCLE_ITEM   (UINT32_C(1) << 1)
#define PLAYER_ACTION_USE_ITEM     (UINT32_C(1) << 2)
#define PLAYER_ACTION_FIRE         (UINT32_C(1) << 3)

typedef struct {
  uint32_t previous_actions[PLAYER_MANAGER_CAPACITY];
  uint32_t pressed_actions[PLAYER_MANAGER_CAPACITY];
} PlayerActionDispatcher;

typedef enum {
  PLAYER_ACTION_DISPATCH_OK = 0,
  PLAYER_ACTION_DISPATCH_ERROR_NULL_ARGUMENT,
  PLAYER_ACTION_DISPATCH_ERROR_INVALID_PLAYER,
  PLAYER_ACTION_DISPATCH_ERROR_SELECTION_QUEUE
} PlayerActionDispatchResult;

void player_action_dispatcher_init(PlayerActionDispatcher *dispatcher);
void player_action_dispatcher_begin_frame(PlayerActionDispatcher *dispatcher);
uint32_t player_action_dispatcher_get_pressed(
    const PlayerActionDispatcher *dispatcher, PlayerId player);
void player_action_dispatcher_clear_player(PlayerActionDispatcher *dispatcher,
                                           PlayerId player);

/*
 * Process one normalized sample for a player. pressed_actions receives rising
 * edges only. Weapon/item cycle edges enqueue one forward step in that
 * player's independent selection queue. Repeated publication of an unchanged
 * action mask does not repeat a held action; frame edges accumulate until reset.
 */
PlayerActionDispatchResult player_action_dispatch(
    PlayerActionDispatcher *dispatcher, SelectionCycleQueue *selection,
    PlayerId player, uint32_t current_actions, uint32_t *pressed_actions);

#ifdef __cplusplus
}
#endif

#endif
