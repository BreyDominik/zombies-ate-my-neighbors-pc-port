#ifndef ZAMN_FOUR_SURVIVORS_PLAYER_GAMEPLAY_STATE_H
#define ZAMN_FOUR_SURVIVORS_PLAYER_GAMEPLAY_STATE_H

#include "player_manager.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PLAYER_GAMEPLAY_WEAPON_SLOTS 14u
#define PLAYER_GAMEPLAY_ITEM_SLOTS 12u
#define PLAYER_GAMEPLAY_SELECTION_NONE UINT16_MAX

typedef struct {
  uint32_t health;
  uint32_t rescued_count;
  uint16_t selected_weapon;
  uint16_t selected_item;
  uint32_t weapons[PLAYER_GAMEPLAY_WEAPON_SLOTS];
  uint32_t items[PLAYER_GAMEPLAY_ITEM_SLOTS];
  bool initialized;
} PlayerGameplayState;

typedef struct {
  PlayerGameplayState slots[PLAYER_MANAGER_CAPACITY];
} PlayerGameplayStateStore;

typedef enum {
  PLAYER_GAMEPLAY_OK = 0,
  PLAYER_GAMEPLAY_ERROR_NULL_ARGUMENT,
  PLAYER_GAMEPLAY_ERROR_INVALID_ID,
  PLAYER_GAMEPLAY_ERROR_ALREADY_INITIALIZED,
  PLAYER_GAMEPLAY_ERROR_NOT_INITIALIZED,
  PLAYER_GAMEPLAY_ERROR_INVALID_SLOT,
  PLAYER_GAMEPLAY_ERROR_OVERFLOW,
  PLAYER_GAMEPLAY_ERROR_UNDERFLOW,
  PLAYER_GAMEPLAY_ERROR_INVALID_DIRECTION
} PlayerGameplayResult;

/* Slot counts mirror the audited legacy inventory layout; gameplay caps are not imposed. */
void player_gameplay_store_init(PlayerGameplayStateStore *store);
PlayerGameplayResult player_gameplay_initialize(PlayerGameplayStateStore *store,
                                                PlayerId id,
                                                uint32_t initial_health);
PlayerGameplayResult player_gameplay_clear(PlayerGameplayStateStore *store,
                                           PlayerId id);
const PlayerGameplayState *player_gameplay_get(
    const PlayerGameplayStateStore *store, PlayerId id);

PlayerGameplayResult player_gameplay_set_health(PlayerGameplayStateStore *store,
                                                PlayerId id, uint32_t health);
PlayerGameplayResult player_gameplay_set_rescued(PlayerGameplayStateStore *store,
                                                 PlayerId id, uint32_t count);
PlayerGameplayResult player_gameplay_add_rescued(PlayerGameplayStateStore *store,
                                                 PlayerId id, uint32_t amount);

PlayerGameplayResult player_gameplay_select_weapon(PlayerGameplayStateStore *store,
                                                   PlayerId id, uint16_t slot);
PlayerGameplayResult player_gameplay_select_item(PlayerGameplayStateStore *store,
                                                 PlayerId id, uint16_t slot);

/* Cycle to the next/previous owned slot (nonzero count); -1 or +1 only. */
PlayerGameplayResult player_gameplay_cycle_weapon(PlayerGameplayStateStore *store,
                                                  PlayerId id, int direction);
PlayerGameplayResult player_gameplay_cycle_item(PlayerGameplayStateStore *store,
                                                PlayerId id, int direction);
PlayerGameplayResult player_gameplay_set_weapon_count(PlayerGameplayStateStore *store,
                                                      PlayerId id, uint16_t slot,
                                                      uint32_t count);
PlayerGameplayResult player_gameplay_add_weapon(PlayerGameplayStateStore *store,
                                                PlayerId id, uint16_t slot,
                                                uint32_t amount);
PlayerGameplayResult player_gameplay_remove_weapon(PlayerGameplayStateStore *store,
                                                   PlayerId id, uint16_t slot,
                                                   uint32_t amount);
PlayerGameplayResult player_gameplay_set_item_count(PlayerGameplayStateStore *store,
                                                    PlayerId id, uint16_t slot,
                                                    uint32_t count);
PlayerGameplayResult player_gameplay_add_item(PlayerGameplayStateStore *store,
                                              PlayerId id, uint16_t slot,
                                              uint32_t amount);
PlayerGameplayResult player_gameplay_remove_item(PlayerGameplayStateStore *store,
                                                 PlayerId id, uint16_t slot,
                                                 uint32_t amount);

#ifdef __cplusplus
}
#endif

#endif
