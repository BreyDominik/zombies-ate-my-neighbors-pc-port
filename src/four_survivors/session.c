#include "session.h"

#include <stddef.h>

static bool player_id_valid(PlayerId player) {
  return (unsigned)player < PLAYER_MANAGER_CAPACITY;
}

static bool player_registered(const FourSurvivorsSession *session,
                              PlayerId player) {
  return player_manager_get(&session->players, player) != NULL;
}

static bool player_active(const FourSurvivorsSession *session,
                          PlayerId player) {
  const Player *entry = player_manager_get(&session->players, player);
  return entry != NULL && entry->state == PLAYER_LIFECYCLE_ACTIVE;
}

static FourSurvivorsSessionResult consume_selection_requests(
    FourSurvivorsSession *session) {
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    const PlayerId player = (PlayerId)i;
    if (!player_active(session, player)) continue;

    for (unsigned int channel = 0; channel < SELECTION_CYCLE_CHANNEL_COUNT;
         ++channel) {
      const int pending =
          selection_cycle_pending(&session->selection_cycle, player, channel);
      if (pending == 0) continue;

      const int direction = pending > 0 ? 1 : -1;
      const PlayerGameplayResult result =
          channel == SELECTION_CYCLE_WEAPON
              ? player_gameplay_cycle_weapon(&session->gameplay, player,
                                             direction)
              : player_gameplay_cycle_item(&session->gameplay, player,
                                           direction);
      if (result != PLAYER_GAMEPLAY_OK)
        return FOUR_SURVIVORS_SESSION_ERROR_STATE_REJECTED;

      (void)selection_cycle_take(&session->selection_cycle, player, channel);
    }
  }
  return FOUR_SURVIVORS_SESSION_OK;
}

void four_survivors_session_init(FourSurvivorsSession *session) {
  if (session == NULL) return;
  player_manager_init(&session->players);
  player_state_store_init(&session->score_lives);
  player_gameplay_store_init(&session->gameplay);
  input_manager_init(&session->input);
  player_action_dispatcher_init(&session->action_dispatcher);
  selection_cycle_init(&session->selection_cycle);
}

FourSurvivorsSessionResult four_survivors_session_register_player(
    FourSurvivorsSession *session, PlayerId player, uint64_t initial_score,
    uint32_t initial_lives, uint32_t initial_health) {
  if (session == NULL) return FOUR_SURVIVORS_SESSION_ERROR_NULL_ARGUMENT;
  if (!player_id_valid(player))
    return FOUR_SURVIVORS_SESSION_ERROR_INVALID_PLAYER;

  PlayerManagerResult registered = player_manager_register(&session->players, player);
  if (registered == PLAYER_MANAGER_ERROR_ALREADY_REGISTERED)
    return FOUR_SURVIVORS_SESSION_ERROR_ALREADY_REGISTERED;
  if (registered != PLAYER_MANAGER_OK)
    return FOUR_SURVIVORS_SESSION_ERROR_STATE_REJECTED;

  if (player_state_initialize(&session->score_lives, player, initial_score,
                              initial_lives) != PLAYER_STATE_OK) {
    (void)player_manager_unregister(&session->players, player);
    return FOUR_SURVIVORS_SESSION_ERROR_STATE_REJECTED;
  }

  if (player_gameplay_initialize(&session->gameplay, player, initial_health) !=
      PLAYER_GAMEPLAY_OK) {
    (void)player_state_clear(&session->score_lives, player);
    (void)player_manager_unregister(&session->players, player);
    return FOUR_SURVIVORS_SESSION_ERROR_STATE_REJECTED;
  }

  return FOUR_SURVIVORS_SESSION_OK;
}

FourSurvivorsSessionResult four_survivors_session_unregister_player(
    FourSurvivorsSession *session, PlayerId player) {
  if (session == NULL) return FOUR_SURVIVORS_SESSION_ERROR_NULL_ARGUMENT;
  if (!player_id_valid(player))
    return FOUR_SURVIVORS_SESSION_ERROR_INVALID_PLAYER;
  if (!player_registered(session, player))
    return FOUR_SURVIVORS_SESSION_ERROR_NOT_REGISTERED;

  if (player_active(session, player))
    (void)player_manager_deactivate(&session->players, player);

  (void)input_frame_clear_player(&session->input.frame, player);
  (void)selection_cycle_clear_player(&session->selection_cycle, player);
  player_action_dispatcher_clear_player(&session->action_dispatcher, player);
  const InputPlayerBinding *binding =
      input_manager_get_binding(&session->input, player);
  if (binding != NULL && binding->gamepad_assigned)
    (void)input_manager_unassign_gamepad(&session->input, player);
  if (binding != NULL && binding->keyboard_enabled)
    (void)input_manager_set_keyboard_enabled(&session->input, player, false);

  (void)player_state_clear(&session->score_lives, player);
  (void)player_gameplay_clear(&session->gameplay, player);
  if (player_manager_unregister(&session->players, player) != PLAYER_MANAGER_OK)
    return FOUR_SURVIVORS_SESSION_ERROR_STATE_REJECTED;
  return FOUR_SURVIVORS_SESSION_OK;
}

FourSurvivorsSessionResult four_survivors_session_activate_player(
    FourSurvivorsSession *session, PlayerId player) {
  if (session == NULL) return FOUR_SURVIVORS_SESSION_ERROR_NULL_ARGUMENT;
  if (!player_id_valid(player))
    return FOUR_SURVIVORS_SESSION_ERROR_INVALID_PLAYER;
  if (!player_registered(session, player))
    return FOUR_SURVIVORS_SESSION_ERROR_NOT_REGISTERED;
  return player_manager_activate(&session->players, player) == PLAYER_MANAGER_OK
             ? FOUR_SURVIVORS_SESSION_OK
             : FOUR_SURVIVORS_SESSION_ERROR_STATE_REJECTED;
}

FourSurvivorsSessionResult four_survivors_session_deactivate_player(
    FourSurvivorsSession *session, PlayerId player) {
  if (session == NULL) return FOUR_SURVIVORS_SESSION_ERROR_NULL_ARGUMENT;
  if (!player_id_valid(player))
    return FOUR_SURVIVORS_SESSION_ERROR_INVALID_PLAYER;
  if (!player_registered(session, player))
    return FOUR_SURVIVORS_SESSION_ERROR_NOT_REGISTERED;
  if (!player_active(session, player))
    return FOUR_SURVIVORS_SESSION_ERROR_NOT_ACTIVE;

  (void)input_frame_clear_player(&session->input.frame, player);
  (void)selection_cycle_clear_player(&session->selection_cycle, player);
  player_action_dispatcher_clear_player(&session->action_dispatcher, player);
  return player_manager_deactivate(&session->players, player) == PLAYER_MANAGER_OK
             ? FOUR_SURVIVORS_SESSION_OK
             : FOUR_SURVIVORS_SESSION_ERROR_STATE_REJECTED;
}

FourSurvivorsSessionResult four_survivors_session_assign_gamepad(
    FourSurvivorsSession *session, PlayerId player, int32_t instance_id) {
  if (session == NULL) return FOUR_SURVIVORS_SESSION_ERROR_NULL_ARGUMENT;
  if (!player_id_valid(player))
    return FOUR_SURVIVORS_SESSION_ERROR_INVALID_PLAYER;
  if (!player_registered(session, player))
    return FOUR_SURVIVORS_SESSION_ERROR_NOT_REGISTERED;
  const InputPlayerBinding *before =
      input_manager_get_binding(&session->input, player);
  const bool was_assigned =
      before != NULL && before->gamepad_assigned &&
      before->gamepad_instance_id == instance_id;
  if (input_manager_assign_gamepad(&session->input, player, instance_id) !=
      INPUT_MANAGER_OK)
    return FOUR_SURVIVORS_SESSION_ERROR_INPUT_REJECTED;
  if (!was_assigned) {
    (void)selection_cycle_clear_player(&session->selection_cycle, player);
    player_action_dispatcher_clear_player(&session->action_dispatcher, player);
  }
  return FOUR_SURVIVORS_SESSION_OK;
}

FourSurvivorsSessionResult four_survivors_session_set_keyboard_enabled(
    FourSurvivorsSession *session, PlayerId player, bool enabled) {
  if (session == NULL) return FOUR_SURVIVORS_SESSION_ERROR_NULL_ARGUMENT;
  if (!player_id_valid(player))
    return FOUR_SURVIVORS_SESSION_ERROR_INVALID_PLAYER;
  if (!player_registered(session, player))
    return FOUR_SURVIVORS_SESSION_ERROR_NOT_REGISTERED;
  const InputPlayerBinding *before =
      input_manager_get_binding(&session->input, player);
  const bool was_enabled = before != NULL && before->keyboard_enabled;
  if (input_manager_set_keyboard_enabled(&session->input, player, enabled) !=
      INPUT_MANAGER_OK)
    return FOUR_SURVIVORS_SESSION_ERROR_INPUT_REJECTED;
  if (was_enabled != enabled) {
    (void)selection_cycle_clear_player(&session->selection_cycle, player);
    player_action_dispatcher_clear_player(&session->action_dispatcher, player);
  }
  return FOUR_SURVIVORS_SESSION_OK;
}

FourSurvivorsSessionResult four_survivors_session_disconnect_gamepad(
    FourSurvivorsSession *session, int32_t instance_id) {
  if (session == NULL) return FOUR_SURVIVORS_SESSION_ERROR_NULL_ARGUMENT;
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    const InputPlayerBinding *binding =
        input_manager_get_binding(&session->input, (PlayerId)i);
    if (binding != NULL && binding->gamepad_assigned &&
        binding->gamepad_instance_id == instance_id) {
      if (input_manager_disconnect_gamepad(&session->input, instance_id) !=
          INPUT_MANAGER_OK)
        return FOUR_SURVIVORS_SESSION_ERROR_INPUT_REJECTED;
      (void)selection_cycle_clear_player(&session->selection_cycle,
                                         (PlayerId)i);
      player_action_dispatcher_clear_player(&session->action_dispatcher,
                                            (PlayerId)i);
      return FOUR_SURVIVORS_SESSION_OK;
    }
  }
  return FOUR_SURVIVORS_SESSION_ERROR_INPUT_REJECTED;
}


FourSurvivorsSessionResult four_survivors_session_apply_selection_cycles(
    FourSurvivorsSession *session) {
  if (session == NULL) return FOUR_SURVIVORS_SESSION_ERROR_NULL_ARGUMENT;
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    const PlayerId player = (PlayerId)i;
    if (!player_active(session, player)) continue;
    for (unsigned int channel = 0; channel < SELECTION_CYCLE_CHANNEL_COUNT;
         ++channel) {
      const int direction =
          selection_cycle_pending(&session->selection_cycle, player, channel);
      if (direction == 0) continue;
      PlayerGameplayResult applied =
          channel == SELECTION_CYCLE_WEAPON
              ? player_gameplay_cycle_weapon(&session->gameplay, player,
                                             direction > 0 ? 1 : -1)
              : player_gameplay_cycle_item(&session->gameplay, player,
                                           direction > 0 ? 1 : -1);
      if (applied != PLAYER_GAMEPLAY_OK)
        return FOUR_SURVIVORS_SESSION_ERROR_STATE_REJECTED;
      (void)selection_cycle_take(&session->selection_cycle, player, channel);
    }
  }
  return FOUR_SURVIVORS_SESSION_OK;
}

FourSurvivorsSessionResult four_survivors_session_begin_frame(
    FourSurvivorsSession *session) {
  if (session == NULL) return FOUR_SURVIVORS_SESSION_ERROR_NULL_ARGUMENT;
  if (input_manager_begin_frame(&session->input) != INPUT_MANAGER_OK)
    return FOUR_SURVIVORS_SESSION_ERROR_INPUT_REJECTED;
  player_action_dispatcher_begin_frame(&session->action_dispatcher);
  if (selection_cycle_age(&session->selection_cycle) != SELECTION_CYCLE_OK)
    return FOUR_SURVIVORS_SESSION_ERROR_STATE_REJECTED;
  return consume_selection_requests(session);
}

FourSurvivorsSessionResult four_survivors_session_publish_input(
    FourSurvivorsSession *session, PlayerId player,
    const PlayerInputSample *sample) {
  if (session == NULL) return FOUR_SURVIVORS_SESSION_ERROR_NULL_ARGUMENT;
  if (!player_id_valid(player))
    return FOUR_SURVIVORS_SESSION_ERROR_INVALID_PLAYER;
  if (!player_registered(session, player))
    return FOUR_SURVIVORS_SESSION_ERROR_NOT_REGISTERED;
  if (!player_active(session, player))
    return FOUR_SURVIVORS_SESSION_ERROR_NOT_ACTIVE;
  if (input_manager_publish_sample(&session->input, player, sample) !=
      INPUT_MANAGER_OK)
    return FOUR_SURVIVORS_SESSION_ERROR_INPUT_REJECTED;

  uint32_t pressed_actions = 0;
  return player_action_dispatch(&session->action_dispatcher,
                                &session->selection_cycle, player,
                                sample->actions, &pressed_actions) ==
                 PLAYER_ACTION_DISPATCH_OK
             ? FOUR_SURVIVORS_SESSION_OK
             : FOUR_SURVIVORS_SESSION_ERROR_STATE_REJECTED;
}

const Player *four_survivors_session_get_player(
    const FourSurvivorsSession *session, PlayerId player) {
  if (session == NULL || !player_id_valid(player)) return NULL;
  return player_manager_get(&session->players, player);
}

const PlayerState *four_survivors_session_get_score_lives(
    const FourSurvivorsSession *session, PlayerId player) {
  if (session == NULL || !player_id_valid(player) ||
      !player_registered(session, player))
    return NULL;
  return player_state_get(&session->score_lives, player);
}

const PlayerGameplayState *four_survivors_session_get_gameplay(
    const FourSurvivorsSession *session, PlayerId player) {
  if (session == NULL || !player_id_valid(player) ||
      !player_registered(session, player))
    return NULL;
  return player_gameplay_get(&session->gameplay, player);
}

uint32_t four_survivors_session_get_pressed_actions(
    const FourSurvivorsSession *session, PlayerId player) {
  if (session == NULL || !player_id_valid(player) ||
      !player_active(session, player))
    return 0u;
  return player_action_dispatcher_get_pressed(&session->action_dispatcher,
                                              player);
}

const PlayerInputSample *four_survivors_session_get_input(
    const FourSurvivorsSession *session, PlayerId player) {
  if (session == NULL || !player_id_valid(player) ||
      !player_active(session, player))
    return NULL;
  return input_manager_get_sample(&session->input, player);
}
