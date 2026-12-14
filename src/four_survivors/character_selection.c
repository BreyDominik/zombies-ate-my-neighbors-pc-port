#include "character_selection.h"

#include <string.h>

static bool player_valid(PlayerId player) {
  return (unsigned)player < PLAYER_MANAGER_CAPACITY;
}

static bool catalog_valid(const CharacterSelectionCatalog *catalog) {
  if (catalog == NULL || catalog->character_ids == NULL ||
      catalog->character_count == 0u)
    return false;

  for (size_t i = 0; i < catalog->character_count; ++i) {
    for (size_t j = i + 1u; j < catalog->character_count; ++j) {
      if (catalog->character_ids[i] == catalog->character_ids[j])
        return false;
    }
  }
  return true;
}

static bool catalog_contains(const CharacterSelectionCatalog *catalog,
                             uint16_t character_id) {
  for (size_t i = 0; i < catalog->character_count; ++i) {
    if (catalog->character_ids[i] == character_id) return true;
  }
  return false;
}

CharacterSelectionResult character_selection_init(
    CharacterSelection *selection, const CharacterSelectionCatalog *catalog) {
  if (selection == NULL || catalog == NULL)
    return CHARACTER_SELECTION_ERROR_NULL_ARGUMENT;
  if (!catalog_valid(catalog))
    return CHARACTER_SELECTION_ERROR_INVALID_CATALOG;

  memset(selection, 0, sizeof *selection);
  selection->catalog = *catalog;
  return CHARACTER_SELECTION_OK;
}

static const uint16_t original_character_ids[
    CHARACTER_SELECTION_ORIGINAL_CHARACTER_COUNT] = {
    CHARACTER_SELECTION_ORIGINAL_CHARACTER_ID_1,
    CHARACTER_SELECTION_ORIGINAL_CHARACTER_ID_2};

CharacterSelectionResult character_selection_init_original_roster(
    CharacterSelection *selection, bool allow_duplicates) {
  const CharacterSelectionCatalog catalog = {
      original_character_ids, CHARACTER_SELECTION_ORIGINAL_CHARACTER_COUNT,
      allow_duplicates};
  return character_selection_init(selection, &catalog);
}

CharacterSelectionResult character_selection_set(
    CharacterSelection *selection, PlayerId player, uint16_t character_id) {
  if (selection == NULL) return CHARACTER_SELECTION_ERROR_NULL_ARGUMENT;
  if (!player_valid(player))
    return CHARACTER_SELECTION_ERROR_INVALID_PLAYER;
  if (!catalog_valid(&selection->catalog))
    return CHARACTER_SELECTION_ERROR_INVALID_CATALOG;
  if (!catalog_contains(&selection->catalog, character_id))
    return CHARACTER_SELECTION_ERROR_UNKNOWN_CHARACTER;

  if (!selection->catalog.allow_duplicates) {
    for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
      if (i != (size_t)player && selection->selected[i] &&
          selection->selected_id[i] == character_id)
        return CHARACTER_SELECTION_ERROR_DUPLICATE_CHARACTER;
    }
  }

  selection->selected_id[player] = character_id;
  selection->selected[player] = true;
  return CHARACTER_SELECTION_OK;
}

CharacterSelectionResult character_selection_clear(
    CharacterSelection *selection, PlayerId player) {
  if (selection == NULL) return CHARACTER_SELECTION_ERROR_NULL_ARGUMENT;
  if (!player_valid(player))
    return CHARACTER_SELECTION_ERROR_INVALID_PLAYER;

  selection->selected[player] = false;
  selection->selected_id[player] = 0;
  return CHARACTER_SELECTION_OK;
}


static bool character_available_to_player(const CharacterSelection *selection,
                                          PlayerId player,
                                          uint16_t character_id) {
  if (selection->catalog.allow_duplicates) return true;
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    if (i != (size_t)player && selection->selected[i] &&
        selection->selected_id[i] == character_id)
      return false;
  }
  return true;
}

CharacterSelectionResult character_selection_cycle(
    CharacterSelection *selection, PlayerId player, int direction,
    uint16_t *character_id) {
  if (selection == NULL || character_id == NULL)
    return CHARACTER_SELECTION_ERROR_NULL_ARGUMENT;
  if (!player_valid(player))
    return CHARACTER_SELECTION_ERROR_INVALID_PLAYER;
  if (!catalog_valid(&selection->catalog))
    return CHARACTER_SELECTION_ERROR_INVALID_CATALOG;
  if (direction != -1 && direction != 1)
    return CHARACTER_SELECTION_ERROR_INVALID_DIRECTION;

  const size_t count = selection->catalog.character_count;
  size_t index = direction > 0 ? 0u : count - 1u;
  if (selection->selected[player]) {
    bool current_found = false;
    for (size_t i = 0; i < count; ++i) {
      if (selection->catalog.character_ids[i] ==
          selection->selected_id[player]) {
        index = direction > 0 ? (i + 1u) % count
                             : (i + count - 1u) % count;
        current_found = true;
        break;
      }
    }
    if (!current_found) return CHARACTER_SELECTION_ERROR_UNKNOWN_CHARACTER;
  }

  for (size_t visited = 0; visited < count; ++visited) {
    const uint16_t candidate = selection->catalog.character_ids[index];
    if (character_available_to_player(selection, player, candidate)) {
      const CharacterSelectionResult set =
          character_selection_set(selection, player, candidate);
      if (set != CHARACTER_SELECTION_OK) return set;
      *character_id = candidate;
      return CHARACTER_SELECTION_OK;
    }
    index = direction > 0 ? (index + 1u) % count
                         : (index + count - 1u) % count;
  }
  return CHARACTER_SELECTION_ERROR_NO_AVAILABLE_CHARACTER;
}

CharacterSelectionResult character_selection_get(
    const CharacterSelection *selection, PlayerId player,
    uint16_t *character_id) {
  if (selection == NULL || character_id == NULL)
    return CHARACTER_SELECTION_ERROR_NULL_ARGUMENT;
  if (!player_valid(player))
    return CHARACTER_SELECTION_ERROR_INVALID_PLAYER;
  if (!catalog_valid(&selection->catalog))
    return CHARACTER_SELECTION_ERROR_INVALID_CATALOG;
  if (!selection->selected[player])
    return CHARACTER_SELECTION_ERROR_NOT_SELECTED;

  *character_id = selection->selected_id[player];
  return CHARACTER_SELECTION_OK;
}

size_t character_selection_selected_count(
    const CharacterSelection *selection) {
  if (selection == NULL || !catalog_valid(&selection->catalog)) return 0u;

  size_t count = 0u;
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i)
    if (selection->selected[i]) ++count;
  return count;
}
