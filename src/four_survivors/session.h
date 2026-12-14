#ifndef ZAMN_FOUR_SURVIVORS_SESSION_H
#define ZAMN_FOUR_SURVIVORS_SESSION_H

#include "input_manager.h"
#include "input_actions.h"
#include "player_gameplay_state.h"
#include "player_manager.h"
#include "player_state.h"
#include "selection_cycle.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Coordinates the already isolated logical-player, state and input modules.
 * This is not an actor/thread runtime and does not access WRAM or SDL.
 */
typedef struct {
  PlayerManager players;
  PlayerStateStore score_lives;
  PlayerGameplayStateStore gameplay;
  InputManager input;
  PlayerActionDispatcher action_dispatcher;
  SelectionCycleQueue selection_cycle;
} FourSurvivorsSession;

typedef enum {
  FOUR_SURVIVORS_SESSION_OK = 0,
  FOUR_SURVIVORS_SESSION_ERROR_NULL_ARGUMENT,
  FOUR_SURVIVORS_SESSION_ERROR_INVALID_PLAYER,
  FOUR_SURVIVORS_SESSION_ERROR_ALREADY_REGISTERED,
  FOUR_SURVIVORS_SESSION_ERROR_NOT_REGISTERED,
  FOUR_SURVIVORS_SESSION_ERROR_NOT_ACTIVE,
  FOUR_SURVIVORS_SESSION_ERROR_INPUT_REJECTED,
  FOUR_SURVIVORS_SESSION_ERROR_STATE_REJECTED
} FourSurvivorsSessionResult;

void four_survivors_session_init(FourSurvivorsSession *session);

FourSurvivorsSessionResult four_survivors_session_register_player(
    FourSurvivorsSession *session, PlayerId player, uint64_t initial_score,
    uint32_t initial_lives, uint32_t initial_health);
FourSurvivorsSessionResult four_survivors_session_unregister_player(
    FourSurvivorsSession *session, PlayerId player);
FourSurvivorsSessionResult four_survivors_session_activate_player(
    FourSurvivorsSession *session, PlayerId player);
FourSurvivorsSessionResult four_survivors_session_deactivate_player(
    FourSurvivorsSession *session, PlayerId player);

FourSurvivorsSessionResult four_survivors_session_assign_gamepad(
    FourSurvivorsSession *session, PlayerId player, int32_t instance_id);
FourSurvivorsSessionResult four_survivors_session_set_keyboard_enabled(
    FourSurvivorsSession *session, PlayerId player, bool enabled);
FourSurvivorsSessionResult four_survivors_session_disconnect_gamepad(
    FourSurvivorsSession *session, int32_t instance_id);

/* Apply at most one queued weapon/item step for each active player. */
FourSurvivorsSessionResult four_survivors_session_apply_selection_cycles(
    FourSurvivorsSession *session);

FourSurvivorsSessionResult four_survivors_session_begin_frame(
    FourSurvivorsSession *session);
FourSurvivorsSessionResult four_survivors_session_publish_input(
    FourSurvivorsSession *session, PlayerId player,
    const PlayerInputSample *sample);

const Player *four_survivors_session_get_player(
    const FourSurvivorsSession *session, PlayerId player);
const PlayerState *four_survivors_session_get_score_lives(
    const FourSurvivorsSession *session, PlayerId player);
const PlayerGameplayState *four_survivors_session_get_gameplay(
    const FourSurvivorsSession *session, PlayerId player);
uint32_t four_survivors_session_get_pressed_actions(
    const FourSurvivorsSession *session, PlayerId player);
const PlayerInputSample *four_survivors_session_get_input(
    const FourSurvivorsSession *session, PlayerId player);

#ifdef __cplusplus
}
#endif

#endif
