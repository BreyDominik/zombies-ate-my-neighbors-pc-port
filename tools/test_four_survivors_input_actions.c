#include "input_actions.h"

#include <assert.h>
#include <stdio.h>

static void test_cycle_actions_are_routed_per_player(void) {
  PlayerActionDispatcher dispatcher;
  SelectionCycleQueue queue;
  uint32_t pressed = 0;

  player_action_dispatcher_init(&dispatcher);
  selection_cycle_init(&queue);
  assert(player_action_dispatch(&dispatcher, &queue, PLAYER_ID_P1,
                                PLAYER_ACTION_CYCLE_WEAPON, &pressed) ==
         PLAYER_ACTION_DISPATCH_OK);
  assert(pressed == PLAYER_ACTION_CYCLE_WEAPON);
  assert(selection_cycle_pending(&queue, PLAYER_ID_P1,
                                 SELECTION_CYCLE_WEAPON) == 1);
  assert(selection_cycle_pending(&queue, PLAYER_ID_P2,
                                 SELECTION_CYCLE_WEAPON) == 0);

  assert(player_action_dispatch(&dispatcher, &queue, PLAYER_ID_P4,
                                PLAYER_ACTION_CYCLE_ITEM, &pressed) ==
         PLAYER_ACTION_DISPATCH_OK);
  assert(pressed == PLAYER_ACTION_CYCLE_ITEM);
  assert(selection_cycle_pending(&queue, PLAYER_ID_P4,
                                 SELECTION_CYCLE_ITEM) == 1);
  assert(selection_cycle_pending(&queue, PLAYER_ID_P1,
                                 SELECTION_CYCLE_ITEM) == 0);
}

static void test_held_actions_do_not_repeat(void) {
  PlayerActionDispatcher dispatcher;
  SelectionCycleQueue queue;
  uint32_t pressed = 0;

  player_action_dispatcher_init(&dispatcher);
  selection_cycle_init(&queue);
  assert(player_action_dispatch(&dispatcher, &queue, PLAYER_ID_P2,
                                PLAYER_ACTION_CYCLE_WEAPON, &pressed) ==
         PLAYER_ACTION_DISPATCH_OK);
  assert(player_action_dispatch(&dispatcher, &queue, PLAYER_ID_P2,
                                PLAYER_ACTION_CYCLE_WEAPON, &pressed) ==
         PLAYER_ACTION_DISPATCH_OK);
  assert(pressed == 0u);
  assert(selection_cycle_pending(&queue, PLAYER_ID_P2,
                                 SELECTION_CYCLE_WEAPON) == 1);
}

static void test_release_then_press_generates_new_edge(void) {
  PlayerActionDispatcher dispatcher;
  SelectionCycleQueue queue;
  uint32_t pressed = 0;

  player_action_dispatcher_init(&dispatcher);
  selection_cycle_init(&queue);
  assert(player_action_dispatch(&dispatcher, &queue, PLAYER_ID_P3,
                                PLAYER_ACTION_CYCLE_ITEM, &pressed) ==
         PLAYER_ACTION_DISPATCH_OK);
  assert(player_action_dispatch(&dispatcher, &queue, PLAYER_ID_P3, 0u,
                                &pressed) == PLAYER_ACTION_DISPATCH_OK);
  assert(pressed == 0u);
  assert(player_action_dispatch(&dispatcher, &queue, PLAYER_ID_P3,
                                PLAYER_ACTION_CYCLE_ITEM, &pressed) ==
         PLAYER_ACTION_DISPATCH_OK);
  assert(pressed == PLAYER_ACTION_CYCLE_ITEM);
  assert(selection_cycle_pending(&queue, PLAYER_ID_P3,
                                 SELECTION_CYCLE_ITEM) == 2);
}

static void test_multiple_actions_preserve_edges(void) {
  PlayerActionDispatcher dispatcher;
  SelectionCycleQueue queue;
  uint32_t pressed = 0;
  const uint32_t actions = PLAYER_ACTION_CYCLE_WEAPON |
                           PLAYER_ACTION_CYCLE_ITEM |
                           PLAYER_ACTION_FIRE |
                           PLAYER_ACTION_USE_ITEM;

  player_action_dispatcher_init(&dispatcher);
  selection_cycle_init(&queue);
  assert(player_action_dispatch(&dispatcher, &queue, PLAYER_ID_P1, actions,
                                &pressed) == PLAYER_ACTION_DISPATCH_OK);
  assert(pressed == actions);
  assert(selection_cycle_pending(&queue, PLAYER_ID_P1,
                                 SELECTION_CYCLE_WEAPON) == 1);
  assert(selection_cycle_pending(&queue, PLAYER_ID_P1,
                                 SELECTION_CYCLE_ITEM) == 1);
}

static void test_clear_player_resets_only_that_players_edges(void) {
  PlayerActionDispatcher dispatcher;
  SelectionCycleQueue queue;
  uint32_t pressed = 0;

  player_action_dispatcher_init(&dispatcher);
  selection_cycle_init(&queue);
  assert(player_action_dispatch(&dispatcher, &queue, PLAYER_ID_P1,
                                PLAYER_ACTION_FIRE, &pressed) ==
         PLAYER_ACTION_DISPATCH_OK);
  assert(player_action_dispatch(&dispatcher, &queue, PLAYER_ID_P2,
                                PLAYER_ACTION_FIRE, &pressed) ==
         PLAYER_ACTION_DISPATCH_OK);
  player_action_dispatcher_clear_player(&dispatcher, PLAYER_ID_P1);
  assert(player_action_dispatch(&dispatcher, &queue, PLAYER_ID_P1,
                                PLAYER_ACTION_FIRE, &pressed) ==
         PLAYER_ACTION_DISPATCH_OK);
  assert(pressed == PLAYER_ACTION_FIRE);
  assert(player_action_dispatch(&dispatcher, &queue, PLAYER_ID_P2,
                                PLAYER_ACTION_FIRE, &pressed) ==
         PLAYER_ACTION_DISPATCH_OK);
  assert(pressed == 0u);
}

static void test_invalid_arguments_are_rejected(void) {
  PlayerActionDispatcher dispatcher;
  SelectionCycleQueue queue;
  uint32_t pressed = 0;

  player_action_dispatcher_init(&dispatcher);
  selection_cycle_init(&queue);
  assert(player_action_dispatch(NULL, &queue, PLAYER_ID_P1, 0u, &pressed) ==
         PLAYER_ACTION_DISPATCH_ERROR_NULL_ARGUMENT);
  assert(player_action_dispatch(&dispatcher, NULL, PLAYER_ID_P1, 0u, &pressed) ==
         PLAYER_ACTION_DISPATCH_ERROR_NULL_ARGUMENT);
  assert(player_action_dispatch(&dispatcher, &queue, PLAYER_ID_P1, 0u, NULL) ==
         PLAYER_ACTION_DISPATCH_ERROR_NULL_ARGUMENT);
  assert(player_action_dispatch(&dispatcher, &queue, (PlayerId)4, 0u,
                                &pressed) ==
         PLAYER_ACTION_DISPATCH_ERROR_INVALID_PLAYER);
}

static void test_pressed_edges_accumulate_until_frame_reset(void) {
  PlayerActionDispatcher dispatcher;
  SelectionCycleQueue queue;
  uint32_t pressed = 0;
  player_action_dispatcher_init(&dispatcher);
  selection_cycle_init(&queue);
  assert(player_action_dispatch(&dispatcher, &queue, PLAYER_ID_P1,
                                PLAYER_ACTION_FIRE, &pressed) ==
         PLAYER_ACTION_DISPATCH_OK);
  assert(player_action_dispatcher_get_pressed(&dispatcher, PLAYER_ID_P1) ==
         PLAYER_ACTION_FIRE);
  assert(player_action_dispatch(&dispatcher, &queue, PLAYER_ID_P1,
                                PLAYER_ACTION_FIRE | PLAYER_ACTION_USE_ITEM,
                                &pressed) == PLAYER_ACTION_DISPATCH_OK);
  assert(pressed == PLAYER_ACTION_USE_ITEM);
  assert(player_action_dispatcher_get_pressed(&dispatcher, PLAYER_ID_P1) ==
         (PLAYER_ACTION_FIRE | PLAYER_ACTION_USE_ITEM));
  player_action_dispatcher_begin_frame(&dispatcher);
  assert(player_action_dispatcher_get_pressed(&dispatcher, PLAYER_ID_P1) == 0u);
  assert(dispatcher.previous_actions[PLAYER_ID_P1] ==
         (PLAYER_ACTION_FIRE | PLAYER_ACTION_USE_ITEM));
}

int main(void) {
  test_cycle_actions_are_routed_per_player();
  test_held_actions_do_not_repeat();
  test_release_then_press_generates_new_edge();
  test_multiple_actions_preserve_edges();
  test_clear_player_resets_only_that_players_edges();
  test_invalid_arguments_are_rejected();
  test_pressed_edges_accumulate_until_frame_reset();
  puts("Four Survivors input actions: 7/7 tests passed");
  return 0;
}
