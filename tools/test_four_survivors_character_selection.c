#include "character_selection.h"

#include <assert.h>
#include <stdio.h>

static const uint16_t TEST_CHARACTER_IDS[] = {3u, 7u, 11u, 19u};

static CharacterSelectionCatalog catalog(bool allow_duplicates) {
  CharacterSelectionCatalog value = {
      TEST_CHARACTER_IDS,
      sizeof TEST_CHARACTER_IDS / sizeof TEST_CHARACTER_IDS[0],
      allow_duplicates};
  return value;
}

static void test_four_players_select_independently(void) {
  CharacterSelection selection;
  const CharacterSelectionCatalog c = catalog(false);
  uint16_t id = 0;

  assert(character_selection_init(&selection, &c) == CHARACTER_SELECTION_OK);
  assert(character_selection_set(&selection, PLAYER_ID_P1, 3u) ==
         CHARACTER_SELECTION_OK);
  assert(character_selection_set(&selection, PLAYER_ID_P2, 7u) ==
         CHARACTER_SELECTION_OK);
  assert(character_selection_set(&selection, PLAYER_ID_P3, 11u) ==
         CHARACTER_SELECTION_OK);
  assert(character_selection_set(&selection, PLAYER_ID_P4, 19u) ==
         CHARACTER_SELECTION_OK);
  assert(character_selection_selected_count(&selection) == 4u);
  assert(character_selection_get(&selection, PLAYER_ID_P3, &id) ==
         CHARACTER_SELECTION_OK);
  assert(id == 11u);
}

static void test_duplicate_policy_is_configurable(void) {
  CharacterSelection selection;
  CharacterSelectionCatalog unique = catalog(false);
  CharacterSelectionCatalog duplicates = catalog(true);

  assert(character_selection_init(&selection, &unique) ==
         CHARACTER_SELECTION_OK);
  assert(character_selection_set(&selection, PLAYER_ID_P1, 7u) ==
         CHARACTER_SELECTION_OK);
  assert(character_selection_set(&selection, PLAYER_ID_P4, 7u) ==
         CHARACTER_SELECTION_ERROR_DUPLICATE_CHARACTER);
  assert(character_selection_get(&selection, PLAYER_ID_P4,
                                 &(uint16_t){0}) ==
         CHARACTER_SELECTION_ERROR_NOT_SELECTED);

  assert(character_selection_init(&selection, &duplicates) ==
         CHARACTER_SELECTION_OK);
  assert(character_selection_set(&selection, PLAYER_ID_P1, 7u) ==
         CHARACTER_SELECTION_OK);
  assert(character_selection_set(&selection, PLAYER_ID_P4, 7u) ==
         CHARACTER_SELECTION_OK);
}

static void test_reselection_by_same_player_is_allowed(void) {
  CharacterSelection selection;
  const CharacterSelectionCatalog c = catalog(false);
  uint16_t id = 0;

  assert(character_selection_init(&selection, &c) == CHARACTER_SELECTION_OK);
  assert(character_selection_set(&selection, PLAYER_ID_P2, 3u) ==
         CHARACTER_SELECTION_OK);
  assert(character_selection_set(&selection, PLAYER_ID_P2, 19u) ==
         CHARACTER_SELECTION_OK);
  assert(character_selection_get(&selection, PLAYER_ID_P2, &id) ==
         CHARACTER_SELECTION_OK);
  assert(id == 19u);
}

static void test_unknown_character_is_rejected_atomically(void) {
  CharacterSelection selection;
  const CharacterSelectionCatalog c = catalog(true);
  uint16_t id = 0;

  assert(character_selection_init(&selection, &c) == CHARACTER_SELECTION_OK);
  assert(character_selection_set(&selection, PLAYER_ID_P1, 3u) ==
         CHARACTER_SELECTION_OK);
  assert(character_selection_set(&selection, PLAYER_ID_P1, 999u) ==
         CHARACTER_SELECTION_ERROR_UNKNOWN_CHARACTER);
  assert(character_selection_get(&selection, PLAYER_ID_P1, &id) ==
         CHARACTER_SELECTION_OK);
  assert(id == 3u);
}

static void test_clear_is_player_local(void) {
  CharacterSelection selection;
  const CharacterSelectionCatalog c = catalog(true);
  uint16_t id = 0;

  assert(character_selection_init(&selection, &c) == CHARACTER_SELECTION_OK);
  assert(character_selection_set(&selection, PLAYER_ID_P1, 3u) ==
         CHARACTER_SELECTION_OK);
  assert(character_selection_set(&selection, PLAYER_ID_P3, 11u) ==
         CHARACTER_SELECTION_OK);
  assert(character_selection_clear(&selection, PLAYER_ID_P1) ==
         CHARACTER_SELECTION_OK);
  assert(character_selection_get(&selection, PLAYER_ID_P1, &id) ==
         CHARACTER_SELECTION_ERROR_NOT_SELECTED);
  assert(character_selection_get(&selection, PLAYER_ID_P3, &id) ==
         CHARACTER_SELECTION_OK);
  assert(id == 11u);
}

static void test_invalid_catalogs_are_rejected(void) {
  CharacterSelection selection;
  const uint16_t duplicates[] = {1u, 1u};
  const CharacterSelectionCatalog empty = {TEST_CHARACTER_IDS, 0u, true};
  const CharacterSelectionCatalog missing = {NULL, 2u, true};
  const CharacterSelectionCatalog repeated = {duplicates, 2u, true};

  assert(character_selection_init(&selection, &empty) ==
         CHARACTER_SELECTION_ERROR_INVALID_CATALOG);
  assert(character_selection_init(&selection, &missing) ==
         CHARACTER_SELECTION_ERROR_INVALID_CATALOG);
  assert(character_selection_init(&selection, &repeated) ==
         CHARACTER_SELECTION_ERROR_INVALID_CATALOG);
}

static void test_invalid_arguments_are_rejected(void) {
  CharacterSelection selection;
  const CharacterSelectionCatalog c = catalog(true);

  assert(character_selection_init(NULL, &c) ==
         CHARACTER_SELECTION_ERROR_NULL_ARGUMENT);
  assert(character_selection_init(&selection, NULL) ==
         CHARACTER_SELECTION_ERROR_NULL_ARGUMENT);
  assert(character_selection_init(&selection, &c) == CHARACTER_SELECTION_OK);
  assert(character_selection_set(NULL, PLAYER_ID_P1, 3u) ==
         CHARACTER_SELECTION_ERROR_NULL_ARGUMENT);
  assert(character_selection_set(&selection, (PlayerId)4, 3u) ==
         CHARACTER_SELECTION_ERROR_INVALID_PLAYER);
  assert(character_selection_clear(&selection, (PlayerId)4) ==
         CHARACTER_SELECTION_ERROR_INVALID_PLAYER);
  assert(character_selection_get(&selection, PLAYER_ID_P1, NULL) ==
         CHARACTER_SELECTION_ERROR_NULL_ARGUMENT);
  assert(character_selection_get(&selection, (PlayerId)4, &(uint16_t){0}) ==
         CHARACTER_SELECTION_ERROR_INVALID_PLAYER);
  assert(character_selection_selected_count(NULL) == 0u);
}

static void test_original_two_portrait_ids_can_be_shared_by_four_players(void) {
  CharacterSelection selection;
  uint16_t id = 0;

  assert(character_selection_init_original_roster(&selection, true) ==
         CHARACTER_SELECTION_OK);
  assert(character_selection_set(&selection, PLAYER_ID_P1, 0u) ==
         CHARACTER_SELECTION_OK);
  assert(character_selection_set(&selection, PLAYER_ID_P2, 2u) ==
         CHARACTER_SELECTION_OK);
  assert(character_selection_set(&selection, PLAYER_ID_P3, 0u) ==
         CHARACTER_SELECTION_OK);
  assert(character_selection_set(&selection, PLAYER_ID_P4, 2u) ==
         CHARACTER_SELECTION_OK);
  assert(character_selection_selected_count(&selection) == 4u);
  assert(character_selection_get(&selection, PLAYER_ID_P3, &id) ==
         CHARACTER_SELECTION_OK);
  assert(id == 0u);
  assert(character_selection_get(&selection, PLAYER_ID_P4, &id) ==
         CHARACTER_SELECTION_OK);
  assert(id == 2u);
}

static void test_original_roster_duplicate_policy_is_explicit(void) {
  CharacterSelection selection;
  assert(character_selection_init_original_roster(&selection, false) ==
         CHARACTER_SELECTION_OK);
  assert(character_selection_set(&selection, PLAYER_ID_P1,
                                 CHARACTER_SELECTION_ORIGINAL_CHARACTER_ID_1) ==
         CHARACTER_SELECTION_OK);
  assert(character_selection_set(&selection, PLAYER_ID_P2,
                                 CHARACTER_SELECTION_ORIGINAL_CHARACTER_ID_2) ==
         CHARACTER_SELECTION_OK);
  assert(character_selection_set(&selection, PLAYER_ID_P3,
                                 CHARACTER_SELECTION_ORIGINAL_CHARACTER_ID_1) ==
         CHARACTER_SELECTION_ERROR_DUPLICATE_CHARACTER);
}


static void test_cycle_wraps_in_both_directions(void) {
  CharacterSelection selection;
  uint16_t id = 99u;
  assert(character_selection_init_original_roster(&selection, true) ==
         CHARACTER_SELECTION_OK);
  assert(character_selection_cycle(&selection, PLAYER_ID_P1, 1, &id) ==
         CHARACTER_SELECTION_OK);
  assert(id == 0u);
  assert(character_selection_cycle(&selection, PLAYER_ID_P1, 1, &id) ==
         CHARACTER_SELECTION_OK);
  assert(id == 2u);
  assert(character_selection_cycle(&selection, PLAYER_ID_P1, 1, &id) ==
         CHARACTER_SELECTION_OK);
  assert(id == 0u);
  assert(character_selection_cycle(&selection, PLAYER_ID_P1, -1, &id) ==
         CHARACTER_SELECTION_OK);
  assert(id == 2u);
}

static void test_unique_cycle_skips_taken_characters(void) {
  CharacterSelection selection;
  const CharacterSelectionCatalog c = catalog(false);
  uint16_t id = 0;
  assert(character_selection_init(&selection, &c) == CHARACTER_SELECTION_OK);
  assert(character_selection_set(&selection, PLAYER_ID_P1, 3u) ==
         CHARACTER_SELECTION_OK);
  assert(character_selection_set(&selection, PLAYER_ID_P2, 7u) ==
         CHARACTER_SELECTION_OK);
  assert(character_selection_cycle(&selection, PLAYER_ID_P1, 1, &id) ==
         CHARACTER_SELECTION_OK);
  assert(id == 11u);
}

static void test_cycle_fails_atomically_when_no_character_is_available(void) {
  CharacterSelection selection;
  uint16_t id = 77u;
  assert(character_selection_init_original_roster(&selection, false) ==
         CHARACTER_SELECTION_OK);
  assert(character_selection_set(&selection, PLAYER_ID_P1, 0u) ==
         CHARACTER_SELECTION_OK);
  assert(character_selection_set(&selection, PLAYER_ID_P2, 2u) ==
         CHARACTER_SELECTION_OK);
  assert(character_selection_cycle(&selection, PLAYER_ID_P3, 1, &id) ==
         CHARACTER_SELECTION_ERROR_NO_AVAILABLE_CHARACTER);
  assert(id == 77u);
  assert(character_selection_get(&selection, PLAYER_ID_P3, &id) ==
         CHARACTER_SELECTION_ERROR_NOT_SELECTED);
}

static void test_cycle_rejects_invalid_direction_and_arguments(void) {
  CharacterSelection selection;
  uint16_t id = 77u;
  assert(character_selection_init_original_roster(&selection, true) ==
         CHARACTER_SELECTION_OK);
  assert(character_selection_cycle(&selection, PLAYER_ID_P1, 0, &id) ==
         CHARACTER_SELECTION_ERROR_INVALID_DIRECTION);
  assert(character_selection_cycle(&selection, PLAYER_ID_P1, 1, NULL) ==
         CHARACTER_SELECTION_ERROR_NULL_ARGUMENT);
  assert(character_selection_cycle(NULL, PLAYER_ID_P1, 1, &id) ==
         CHARACTER_SELECTION_ERROR_NULL_ARGUMENT);
}

int main(void) {
  test_four_players_select_independently();
  test_duplicate_policy_is_configurable();
  test_reselection_by_same_player_is_allowed();
  test_unknown_character_is_rejected_atomically();
  test_clear_is_player_local();
  test_invalid_catalogs_are_rejected();
  test_invalid_arguments_are_rejected();
  test_original_two_portrait_ids_can_be_shared_by_four_players();
  test_original_roster_duplicate_policy_is_explicit();
  test_cycle_wraps_in_both_directions();
  test_unique_cycle_skips_taken_characters();
  test_cycle_fails_atomically_when_no_character_is_available();
  test_cycle_rejects_invalid_direction_and_arguments();
  puts("Four Survivors character selection: 13/13 tests passed");
  return 0;
}
