#include "player_gameplay_state.h"

#include <stdint.h>
#include <stdio.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #x); return 1; } } while (0)

int main(void) {
  PlayerGameplayStateStore store;
  const PlayerGameplayState *p1;
  const PlayerGameplayState *p2;
  player_gameplay_store_init(&store);

  CHECK(player_gameplay_initialize(&store, PLAYER_ID_P1, 10u) == PLAYER_GAMEPLAY_OK);
  CHECK(player_gameplay_initialize(&store, PLAYER_ID_P2, 8u) == PLAYER_GAMEPLAY_OK);
  CHECK(player_gameplay_initialize(&store, PLAYER_ID_P3, 7u) == PLAYER_GAMEPLAY_OK);
  CHECK(player_gameplay_initialize(&store, PLAYER_ID_P4, 6u) == PLAYER_GAMEPLAY_OK);
  CHECK(player_gameplay_initialize(&store, PLAYER_ID_P1, 10u) == PLAYER_GAMEPLAY_ERROR_ALREADY_INITIALIZED);

  CHECK(player_gameplay_add_weapon(&store, PLAYER_ID_P1, 13u, 99u) == PLAYER_GAMEPLAY_OK);
  CHECK(player_gameplay_add_item(&store, PLAYER_ID_P2, 11u, 5u) == PLAYER_GAMEPLAY_OK);
  CHECK(player_gameplay_select_weapon(&store, PLAYER_ID_P1, 13u) == PLAYER_GAMEPLAY_OK);
  CHECK(player_gameplay_select_item(&store, PLAYER_ID_P2, 11u) == PLAYER_GAMEPLAY_OK);
  CHECK(player_gameplay_select_weapon(&store, PLAYER_ID_P1, PLAYER_GAMEPLAY_SELECTION_NONE) == PLAYER_GAMEPLAY_OK);
  CHECK(player_gameplay_remove_weapon(&store, PLAYER_ID_P1, 13u, 99u) == PLAYER_GAMEPLAY_OK);
  CHECK(player_gameplay_select_item(&store, PLAYER_ID_P2, PLAYER_GAMEPLAY_SELECTION_NONE) == PLAYER_GAMEPLAY_OK);
  CHECK(player_gameplay_remove_weapon(&store, PLAYER_ID_P1, 13u, 99u) == PLAYER_GAMEPLAY_OK);

  CHECK(player_gameplay_add_rescued(&store, PLAYER_ID_P4, 2u) == PLAYER_GAMEPLAY_OK);

  /* Selection walks only owned slots, wraps, and remains player-local. */
  CHECK(player_gameplay_add_weapon(&store, PLAYER_ID_P1, 2u, 1u) == PLAYER_GAMEPLAY_OK);
  CHECK(player_gameplay_add_weapon(&store, PLAYER_ID_P1, 5u, 1u) == PLAYER_GAMEPLAY_OK);
  CHECK(player_gameplay_cycle_weapon(&store, PLAYER_ID_P1, 1) == PLAYER_GAMEPLAY_OK);
  CHECK(player_gameplay_get(&store, PLAYER_ID_P1)->selected_weapon == 2u);
  CHECK(player_gameplay_cycle_weapon(&store, PLAYER_ID_P1, 1) == PLAYER_GAMEPLAY_OK);
  CHECK(player_gameplay_get(&store, PLAYER_ID_P1)->selected_weapon == 5u);
  CHECK(player_gameplay_cycle_weapon(&store, PLAYER_ID_P1, 1) == PLAYER_GAMEPLAY_OK);
  CHECK(player_gameplay_get(&store, PLAYER_ID_P1)->selected_weapon == 2u);
  CHECK(player_gameplay_cycle_weapon(&store, PLAYER_ID_P1, -1) == PLAYER_GAMEPLAY_OK);
  CHECK(player_gameplay_get(&store, PLAYER_ID_P1)->selected_weapon == 5u);
  CHECK(player_gameplay_cycle_item(&store, PLAYER_ID_P2, 1) == PLAYER_GAMEPLAY_OK);
  CHECK(player_gameplay_get(&store, PLAYER_ID_P2)->selected_item == 11u);
  CHECK(player_gameplay_select_item(&store, PLAYER_ID_P2, PLAYER_GAMEPLAY_SELECTION_NONE) == PLAYER_GAMEPLAY_OK);
  CHECK(player_gameplay_cycle_weapon(&store, PLAYER_ID_P3, 1) == PLAYER_GAMEPLAY_OK);
  CHECK(player_gameplay_get(&store, PLAYER_ID_P3)->selected_weapon == PLAYER_GAMEPLAY_SELECTION_NONE);
  CHECK(player_gameplay_cycle_item(&store, PLAYER_ID_P2, 0) == PLAYER_GAMEPLAY_ERROR_INVALID_DIRECTION);
  CHECK(player_gameplay_add_weapon(&store, PLAYER_ID_P1, 13u, 99u) == PLAYER_GAMEPLAY_OK);
  CHECK(player_gameplay_select_weapon(&store, PLAYER_ID_P1, PLAYER_GAMEPLAY_SELECTION_NONE) == PLAYER_GAMEPLAY_OK);
  CHECK(player_gameplay_set_health(&store, PLAYER_ID_P3, 0u) == PLAYER_GAMEPLAY_OK);
  CHECK(player_gameplay_remove_weapon(&store, PLAYER_ID_P1, 13u, 100u) == PLAYER_GAMEPLAY_ERROR_UNDERFLOW);
  CHECK(player_gameplay_add_item(&store, PLAYER_ID_P2, 11u, UINT32_MAX) == PLAYER_GAMEPLAY_ERROR_OVERFLOW);
  CHECK(player_gameplay_add_rescued(&store, PLAYER_ID_P4, UINT32_MAX) == PLAYER_GAMEPLAY_ERROR_OVERFLOW);

  CHECK(player_gameplay_set_weapon_count(&store, PLAYER_ID_P1, 14u, 1u) == PLAYER_GAMEPLAY_ERROR_INVALID_SLOT);
  CHECK(player_gameplay_set_item_count(&store, PLAYER_ID_P2, 12u, 1u) == PLAYER_GAMEPLAY_ERROR_INVALID_SLOT);
  CHECK(player_gameplay_select_weapon(&store, PLAYER_ID_P1, 14u) == PLAYER_GAMEPLAY_ERROR_INVALID_SLOT);
  CHECK(player_gameplay_select_item(&store, PLAYER_ID_P2, 12u) == PLAYER_GAMEPLAY_ERROR_INVALID_SLOT);

  p1 = player_gameplay_get(&store, PLAYER_ID_P1);
  p2 = player_gameplay_get(&store, PLAYER_ID_P2);
  CHECK(p1 != NULL && p1->weapons[13] == 99u && p1->selected_weapon == PLAYER_GAMEPLAY_SELECTION_NONE);
  CHECK(p2 != NULL && p2->items[11] == 5u && p2->selected_item == PLAYER_GAMEPLAY_SELECTION_NONE);
  CHECK(player_gameplay_get(&store, PLAYER_ID_P3)->health == 0u);
  CHECK(player_gameplay_get(&store, PLAYER_ID_P4)->rescued_count == 2u);
  CHECK(player_gameplay_get(&store, (PlayerId)4) == NULL);
  CHECK(player_gameplay_set_health(NULL, PLAYER_ID_P1, 1u) == PLAYER_GAMEPLAY_ERROR_NULL_ARGUMENT);
  CHECK(player_gameplay_clear(&store, PLAYER_ID_P1) == PLAYER_GAMEPLAY_OK);
  CHECK(player_gameplay_get(&store, PLAYER_ID_P1) == NULL);
  CHECK(player_gameplay_add_weapon(&store, PLAYER_ID_P1, 0u, 1u) == PLAYER_GAMEPLAY_ERROR_NOT_INITIALIZED);

  puts("Gameplay-state checks passed.");
  return 0;
}
