#ifndef ZAMN_FOUR_SURVIVORS_CHARACTER_SELECTION_H
#define ZAMN_FOUR_SURVIVORS_CHARACTER_SELECTION_H

#include "player_manager.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * The catalog is supplied by the caller after validating portrait IDs against
 * the game's actual portrait assets. A portrait ID is not a logical PlayerId,
 * collision owner, score side or proof of gameplay sprite compatibility.
 *
 * The catalog storage is borrowed and must outlive the selection object.
 */
typedef struct {
  const uint16_t *character_ids;
  size_t character_count;
  bool allow_duplicates;
} CharacterSelectionCatalog;

typedef struct {
  CharacterSelectionCatalog catalog;
  uint16_t selected_id[PLAYER_MANAGER_CAPACITY];
  bool selected[PLAYER_MANAGER_CAPACITY];
} CharacterSelection;

typedef enum {
  CHARACTER_SELECTION_OK = 0,
  CHARACTER_SELECTION_ERROR_NULL_ARGUMENT,
  CHARACTER_SELECTION_ERROR_INVALID_PLAYER,
  CHARACTER_SELECTION_ERROR_INVALID_CATALOG,
  CHARACTER_SELECTION_ERROR_UNKNOWN_CHARACTER,
  CHARACTER_SELECTION_ERROR_DUPLICATE_CHARACTER,
  CHARACTER_SELECTION_ERROR_NOT_SELECTED,
  CHARACTER_SELECTION_ERROR_INVALID_DIRECTION,
  CHARACTER_SELECTION_ERROR_NO_AVAILABLE_CHARACTER
} CharacterSelectionResult;

#define CHARACTER_SELECTION_ORIGINAL_CHARACTER_COUNT 2u
#define CHARACTER_SELECTION_ORIGINAL_CHARACTER_ID_1 0u
#define CHARACTER_SELECTION_ORIGINAL_CHARACTER_ID_2 2u

/* Initialize from the two IDs accepted by the original portrait-copy path.
 * Duplicate selection remains an explicit caller policy. */
CharacterSelectionResult character_selection_init_original_roster(
    CharacterSelection *selection, bool allow_duplicates);

CharacterSelectionResult character_selection_init(
    CharacterSelection *selection, const CharacterSelectionCatalog *catalog);

CharacterSelectionResult character_selection_set(
    CharacterSelection *selection, PlayerId player, uint16_t character_id);

CharacterSelectionResult character_selection_clear(
    CharacterSelection *selection, PlayerId player);

CharacterSelectionResult character_selection_cycle(
    CharacterSelection *selection, PlayerId player, int direction,
    uint16_t *character_id);

CharacterSelectionResult character_selection_get(
    const CharacterSelection *selection, PlayerId player,
    uint16_t *character_id);

size_t character_selection_selected_count(
    const CharacterSelection *selection);

#ifdef __cplusplus
}
#endif

#endif
