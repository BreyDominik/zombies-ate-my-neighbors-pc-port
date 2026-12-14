#include "lobby.h"

#include <string.h>

static bool player_valid(PlayerId player) {
  return (unsigned)player < PLAYER_MANAGER_CAPACITY;
}

static bool lobby_valid(const FourSurvivorsLobby *lobby) {
  return lobby != NULL && lobby->initialized;
}

FourSurvivorsLobbyResult four_survivors_lobby_init(
    FourSurvivorsLobby *lobby, bool allow_duplicate_characters) {
  if (lobby == NULL) return FOUR_SURVIVORS_LOBBY_ERROR_NULL_ARGUMENT;
  memset(lobby, 0, sizeof *lobby);
  if (character_selection_init_original_roster(
          &lobby->characters, allow_duplicate_characters) !=
      CHARACTER_SELECTION_OK)
    return FOUR_SURVIVORS_LOBBY_ERROR_CHARACTER_SELECTION_REJECTED;
  lobby->initialized = true;
  return FOUR_SURVIVORS_LOBBY_OK;
}

FourSurvivorsLobbyResult four_survivors_lobby_join(
    FourSurvivorsLobby *lobby, PlayerId player) {
  if (lobby == NULL) return FOUR_SURVIVORS_LOBBY_ERROR_NULL_ARGUMENT;
  if (!lobby_valid(lobby)) return FOUR_SURVIVORS_LOBBY_ERROR_NOT_INITIALIZED;
  if (!player_valid(player)) return FOUR_SURVIVORS_LOBBY_ERROR_INVALID_PLAYER;
  if (lobby->joined[player]) return FOUR_SURVIVORS_LOBBY_ERROR_ALREADY_JOINED;
  lobby->joined[player] = true;
  lobby->ready[player] = false;
  return FOUR_SURVIVORS_LOBBY_OK;
}

FourSurvivorsLobbyResult four_survivors_lobby_leave(
    FourSurvivorsLobby *lobby, PlayerId player) {
  if (lobby == NULL) return FOUR_SURVIVORS_LOBBY_ERROR_NULL_ARGUMENT;
  if (!lobby_valid(lobby)) return FOUR_SURVIVORS_LOBBY_ERROR_NOT_INITIALIZED;
  if (!player_valid(player)) return FOUR_SURVIVORS_LOBBY_ERROR_INVALID_PLAYER;
  if (!lobby->joined[player]) return FOUR_SURVIVORS_LOBBY_ERROR_NOT_JOINED;
  (void)character_selection_clear(&lobby->characters, player);
  lobby->ready[player] = false;
  lobby->joined[player] = false;
  return FOUR_SURVIVORS_LOBBY_OK;
}

FourSurvivorsLobbyResult four_survivors_lobby_select_character(
    FourSurvivorsLobby *lobby, PlayerId player, uint16_t portrait_character_id) {
  if (lobby == NULL) return FOUR_SURVIVORS_LOBBY_ERROR_NULL_ARGUMENT;
  if (!lobby_valid(lobby)) return FOUR_SURVIVORS_LOBBY_ERROR_NOT_INITIALIZED;
  if (!player_valid(player)) return FOUR_SURVIVORS_LOBBY_ERROR_INVALID_PLAYER;
  if (!lobby->joined[player]) return FOUR_SURVIVORS_LOBBY_ERROR_NOT_JOINED;
  if (lobby->ready[player]) return FOUR_SURVIVORS_LOBBY_ERROR_ALREADY_READY;
  return character_selection_set(&lobby->characters, player,
                                portrait_character_id) ==
                 CHARACTER_SELECTION_OK
             ? FOUR_SURVIVORS_LOBBY_OK
             : FOUR_SURVIVORS_LOBBY_ERROR_CHARACTER_SELECTION_REJECTED;
}


FourSurvivorsLobbyResult four_survivors_lobby_cycle_character(
    FourSurvivorsLobby *lobby, PlayerId player, int direction,
    uint16_t *portrait_character_id) {
  if (lobby == NULL || portrait_character_id == NULL)
    return FOUR_SURVIVORS_LOBBY_ERROR_NULL_ARGUMENT;
  if (!lobby_valid(lobby)) return FOUR_SURVIVORS_LOBBY_ERROR_NOT_INITIALIZED;
  if (!player_valid(player)) return FOUR_SURVIVORS_LOBBY_ERROR_INVALID_PLAYER;
  if (!lobby->joined[player]) return FOUR_SURVIVORS_LOBBY_ERROR_NOT_JOINED;
  if (lobby->ready[player]) return FOUR_SURVIVORS_LOBBY_ERROR_ALREADY_READY;
  const CharacterSelectionResult result =
      character_selection_cycle(&lobby->characters, player, direction,
                                portrait_character_id);
  if (result == CHARACTER_SELECTION_OK) return FOUR_SURVIVORS_LOBBY_OK;
  if (result == CHARACTER_SELECTION_ERROR_INVALID_DIRECTION)
    return FOUR_SURVIVORS_LOBBY_ERROR_INVALID_DIRECTION;
  if (result == CHARACTER_SELECTION_ERROR_NO_AVAILABLE_CHARACTER)
    return FOUR_SURVIVORS_LOBBY_ERROR_NO_AVAILABLE_CHARACTER;
  return FOUR_SURVIVORS_LOBBY_ERROR_CHARACTER_SELECTION_REJECTED;
}

FourSurvivorsLobbyResult four_survivors_lobby_set_ready(
    FourSurvivorsLobby *lobby, PlayerId player, bool ready) {
  if (lobby == NULL) return FOUR_SURVIVORS_LOBBY_ERROR_NULL_ARGUMENT;
  if (!lobby_valid(lobby)) return FOUR_SURVIVORS_LOBBY_ERROR_NOT_INITIALIZED;
  if (!player_valid(player)) return FOUR_SURVIVORS_LOBBY_ERROR_INVALID_PLAYER;
  if (!lobby->joined[player]) return FOUR_SURVIVORS_LOBBY_ERROR_NOT_JOINED;
  if (ready) {
    uint16_t ignored = 0;
    if (character_selection_get(&lobby->characters, player, &ignored) !=
        CHARACTER_SELECTION_OK)
      return FOUR_SURVIVORS_LOBBY_ERROR_CHARACTER_NOT_SELECTED;
  }
  lobby->ready[player] = ready;
  return FOUR_SURVIVORS_LOBBY_OK;
}

FourSurvivorsLobbyResult four_survivors_lobby_get_character(
    const FourSurvivorsLobby *lobby, PlayerId player,
    uint16_t *portrait_character_id) {
  if (lobby == NULL || portrait_character_id == NULL)
    return FOUR_SURVIVORS_LOBBY_ERROR_NULL_ARGUMENT;
  if (!lobby_valid(lobby)) return FOUR_SURVIVORS_LOBBY_ERROR_NOT_INITIALIZED;
  if (!player_valid(player)) return FOUR_SURVIVORS_LOBBY_ERROR_INVALID_PLAYER;
  if (!lobby->joined[player]) return FOUR_SURVIVORS_LOBBY_ERROR_NOT_JOINED;
  return character_selection_get(&lobby->characters, player,
                                 portrait_character_id) ==
                 CHARACTER_SELECTION_OK
             ? FOUR_SURVIVORS_LOBBY_OK
             : FOUR_SURVIVORS_LOBBY_ERROR_CHARACTER_NOT_SELECTED;
}

FourSurvivorsLobbyResult four_survivors_lobby_can_start(
    const FourSurvivorsLobby *lobby, size_t minimum_players, bool *can_start) {
  if (lobby == NULL || can_start == NULL)
    return FOUR_SURVIVORS_LOBBY_ERROR_NULL_ARGUMENT;
  *can_start = false;
  if (!lobby_valid(lobby)) return FOUR_SURVIVORS_LOBBY_ERROR_NOT_INITIALIZED;
  if (minimum_players == 0u || minimum_players > PLAYER_MANAGER_CAPACITY)
    return FOUR_SURVIVORS_LOBBY_ERROR_INVALID_MINIMUM_PLAYERS;

  const size_t joined = four_survivors_lobby_joined_count(lobby);
  if (joined < minimum_players) return FOUR_SURVIVORS_LOBBY_OK;
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    if (lobby->joined[i] && !lobby->ready[i]) return FOUR_SURVIVORS_LOBBY_OK;
  }
  *can_start = true;
  return FOUR_SURVIVORS_LOBBY_OK;
}

bool four_survivors_lobby_is_joined(const FourSurvivorsLobby *lobby,
                                    PlayerId player) {
  return lobby_valid(lobby) && player_valid(player) && lobby->joined[player];
}

bool four_survivors_lobby_is_ready(const FourSurvivorsLobby *lobby,
                                   PlayerId player) {
  return lobby_valid(lobby) && player_valid(player) && lobby->ready[player];
}

size_t four_survivors_lobby_joined_count(const FourSurvivorsLobby *lobby) {
  if (!lobby_valid(lobby)) return 0u;
  size_t count = 0u;
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i)
    if (lobby->joined[i]) ++count;
  return count;
}

size_t four_survivors_lobby_ready_count(const FourSurvivorsLobby *lobby) {
  if (!lobby_valid(lobby)) return 0u;
  size_t count = 0u;
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i)
    if (lobby->joined[i] && lobby->ready[i]) ++count;
  return count;
}
