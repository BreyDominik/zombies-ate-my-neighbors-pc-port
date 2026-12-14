#ifndef ZAMN_FOUR_SURVIVORS_LOBBY_H
#define ZAMN_FOUR_SURVIVORS_LOBBY_H

#include "character_selection.h"

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * ROM-independent lobby state for up to four logical players.
 * Device assignment, rendering, networking and game start are caller-owned.
 */
typedef struct {
  CharacterSelection characters;
  bool initialized;
  bool joined[PLAYER_MANAGER_CAPACITY];
  bool ready[PLAYER_MANAGER_CAPACITY];
} FourSurvivorsLobby;

typedef enum {
  FOUR_SURVIVORS_LOBBY_OK = 0,
  FOUR_SURVIVORS_LOBBY_ERROR_NULL_ARGUMENT,
  FOUR_SURVIVORS_LOBBY_ERROR_NOT_INITIALIZED,
  FOUR_SURVIVORS_LOBBY_ERROR_INVALID_PLAYER,
  FOUR_SURVIVORS_LOBBY_ERROR_ALREADY_JOINED,
  FOUR_SURVIVORS_LOBBY_ERROR_NOT_JOINED,
  FOUR_SURVIVORS_LOBBY_ERROR_ALREADY_READY,
  FOUR_SURVIVORS_LOBBY_ERROR_CHARACTER_NOT_SELECTED,
  FOUR_SURVIVORS_LOBBY_ERROR_CHARACTER_SELECTION_REJECTED,
  FOUR_SURVIVORS_LOBBY_ERROR_INVALID_MINIMUM_PLAYERS,
  FOUR_SURVIVORS_LOBBY_ERROR_INVALID_DIRECTION,
  FOUR_SURVIVORS_LOBBY_ERROR_NO_AVAILABLE_CHARACTER
} FourSurvivorsLobbyResult;

/* The duplicate policy is explicit; this does not select a default game rule. */
FourSurvivorsLobbyResult four_survivors_lobby_init(
    FourSurvivorsLobby *lobby, bool allow_duplicate_characters);

FourSurvivorsLobbyResult four_survivors_lobby_join(
    FourSurvivorsLobby *lobby, PlayerId player);
FourSurvivorsLobbyResult four_survivors_lobby_leave(
    FourSurvivorsLobby *lobby, PlayerId player);
FourSurvivorsLobbyResult four_survivors_lobby_select_character(
    FourSurvivorsLobby *lobby, PlayerId player, uint16_t portrait_character_id);
FourSurvivorsLobbyResult four_survivors_lobby_cycle_character(
    FourSurvivorsLobby *lobby, PlayerId player, int direction,
    uint16_t *portrait_character_id);
FourSurvivorsLobbyResult four_survivors_lobby_set_ready(
    FourSurvivorsLobby *lobby, PlayerId player, bool ready);

FourSurvivorsLobbyResult four_survivors_lobby_get_character(
    const FourSurvivorsLobby *lobby, PlayerId player,
    uint16_t *portrait_character_id);
FourSurvivorsLobbyResult four_survivors_lobby_can_start(
    const FourSurvivorsLobby *lobby, size_t minimum_players, bool *can_start);

bool four_survivors_lobby_is_joined(const FourSurvivorsLobby *lobby,
                                    PlayerId player);
bool four_survivors_lobby_is_ready(const FourSurvivorsLobby *lobby,
                                   PlayerId player);
size_t four_survivors_lobby_joined_count(const FourSurvivorsLobby *lobby);
size_t four_survivors_lobby_ready_count(const FourSurvivorsLobby *lobby);

#ifdef __cplusplus
}
#endif

#endif
