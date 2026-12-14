#include "player_gameplay_state.h"

#include <stddef.h>

static bool player_gameplay_id_valid(PlayerId id) {
  return (unsigned int)id < PLAYER_MANAGER_CAPACITY;
}

static PlayerGameplayState *player_gameplay_find(PlayerGameplayStateStore *store,
                                                 PlayerId id) {
  PlayerGameplayState *state;
  if (store == NULL || !player_gameplay_id_valid(id)) {
    return NULL;
  }
  state = &store->slots[(size_t)id];
  return state->initialized ? state : NULL;
}

static PlayerGameplayResult player_gameplay_validate(
    PlayerGameplayStateStore *store, PlayerId id,
    PlayerGameplayState **out_state) {
  if (store == NULL || out_state == NULL) {
    return PLAYER_GAMEPLAY_ERROR_NULL_ARGUMENT;
  }
  if (!player_gameplay_id_valid(id)) {
    return PLAYER_GAMEPLAY_ERROR_INVALID_ID;
  }
  *out_state = player_gameplay_find(store, id);
  return *out_state == NULL ? PLAYER_GAMEPLAY_ERROR_NOT_INITIALIZED
                            : PLAYER_GAMEPLAY_OK;
}

static PlayerGameplayResult player_gameplay_inventory_change(
    PlayerGameplayStateStore *store, PlayerId id, uint16_t slot,
    uint32_t amount, bool add, bool weapon) {
  PlayerGameplayState *state;
  PlayerGameplayResult result = player_gameplay_validate(store, id, &state);
  uint32_t *count;
  uint16_t capacity = weapon ? PLAYER_GAMEPLAY_WEAPON_SLOTS
                             : PLAYER_GAMEPLAY_ITEM_SLOTS;

  if (result != PLAYER_GAMEPLAY_OK) {
    return result;
  }
  if (slot >= capacity) {
    return PLAYER_GAMEPLAY_ERROR_INVALID_SLOT;
  }
  count = weapon ? &state->weapons[slot] : &state->items[slot];
  if (add) {
    if (UINT32_MAX - *count < amount) {
      return PLAYER_GAMEPLAY_ERROR_OVERFLOW;
    }
    *count += amount;
  } else {
    if (*count < amount) {
      return PLAYER_GAMEPLAY_ERROR_UNDERFLOW;
    }
    *count -= amount;
  }
  return PLAYER_GAMEPLAY_OK;
}

void player_gameplay_store_init(PlayerGameplayStateStore *store) {
  size_t i;
  size_t j;
  if (store == NULL) {
    return;
  }
  for (i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    PlayerGameplayState *state = &store->slots[i];
    state->health = 0u;
    state->rescued_count = 0u;
    state->selected_weapon = PLAYER_GAMEPLAY_SELECTION_NONE;
    state->selected_item = PLAYER_GAMEPLAY_SELECTION_NONE;
    state->initialized = false;
    for (j = 0; j < PLAYER_GAMEPLAY_WEAPON_SLOTS; ++j) {
      state->weapons[j] = 0u;
    }
    for (j = 0; j < PLAYER_GAMEPLAY_ITEM_SLOTS; ++j) {
      state->items[j] = 0u;
    }
  }
}

PlayerGameplayResult player_gameplay_initialize(PlayerGameplayStateStore *store,
                                                PlayerId id,
                                                uint32_t initial_health) {
  PlayerGameplayState *state;
  size_t j;
  if (store == NULL) {
    return PLAYER_GAMEPLAY_ERROR_NULL_ARGUMENT;
  }
  if (!player_gameplay_id_valid(id)) {
    return PLAYER_GAMEPLAY_ERROR_INVALID_ID;
  }
  state = &store->slots[(size_t)id];
  if (state->initialized) {
    return PLAYER_GAMEPLAY_ERROR_ALREADY_INITIALIZED;
  }
  state->health = initial_health;
  state->rescued_count = 0u;
  state->selected_weapon = PLAYER_GAMEPLAY_SELECTION_NONE;
  state->selected_item = PLAYER_GAMEPLAY_SELECTION_NONE;
  for (j = 0; j < PLAYER_GAMEPLAY_WEAPON_SLOTS; ++j) {
    state->weapons[j] = 0u;
  }
  for (j = 0; j < PLAYER_GAMEPLAY_ITEM_SLOTS; ++j) {
    state->items[j] = 0u;
  }
  state->initialized = true;
  return PLAYER_GAMEPLAY_OK;
}

PlayerGameplayResult player_gameplay_clear(PlayerGameplayStateStore *store,
                                           PlayerId id) {
  PlayerGameplayState *state;
  PlayerGameplayResult result = player_gameplay_validate(store, id, &state);
  if (result != PLAYER_GAMEPLAY_OK) {
    return result;
  }
  state->health = 0u;
  state->rescued_count = 0u;
  state->selected_weapon = PLAYER_GAMEPLAY_SELECTION_NONE;
  state->selected_item = PLAYER_GAMEPLAY_SELECTION_NONE;
  state->initialized = false;
  return PLAYER_GAMEPLAY_OK;
}

const PlayerGameplayState *player_gameplay_get(
    const PlayerGameplayStateStore *store, PlayerId id) {
  const PlayerGameplayState *state;
  if (store == NULL || !player_gameplay_id_valid(id)) {
    return NULL;
  }
  state = &store->slots[(size_t)id];
  return state->initialized ? state : NULL;
}

PlayerGameplayResult player_gameplay_set_health(PlayerGameplayStateStore *store,
                                                PlayerId id, uint32_t health) {
  PlayerGameplayState *state;
  PlayerGameplayResult result = player_gameplay_validate(store, id, &state);
  if (result != PLAYER_GAMEPLAY_OK) return result;
  state->health = health;
  return PLAYER_GAMEPLAY_OK;
}

PlayerGameplayResult player_gameplay_set_rescued(PlayerGameplayStateStore *store,
                                                 PlayerId id, uint32_t count) {
  PlayerGameplayState *state;
  PlayerGameplayResult result = player_gameplay_validate(store, id, &state);
  if (result != PLAYER_GAMEPLAY_OK) return result;
  state->rescued_count = count;
  return PLAYER_GAMEPLAY_OK;
}

PlayerGameplayResult player_gameplay_add_rescued(PlayerGameplayStateStore *store,
                                                 PlayerId id, uint32_t amount) {
  PlayerGameplayState *state;
  PlayerGameplayResult result = player_gameplay_validate(store, id, &state);
  if (result != PLAYER_GAMEPLAY_OK) return result;
  if (UINT32_MAX - state->rescued_count < amount) {
    return PLAYER_GAMEPLAY_ERROR_OVERFLOW;
  }
  state->rescued_count += amount;
  return PLAYER_GAMEPLAY_OK;
}

PlayerGameplayResult player_gameplay_select_weapon(PlayerGameplayStateStore *store,
                                                   PlayerId id, uint16_t slot) {
  PlayerGameplayState *state;
  PlayerGameplayResult result = player_gameplay_validate(store, id, &state);
  if (result != PLAYER_GAMEPLAY_OK) return result;
  if (slot != PLAYER_GAMEPLAY_SELECTION_NONE &&
      slot >= PLAYER_GAMEPLAY_WEAPON_SLOTS) {
    return PLAYER_GAMEPLAY_ERROR_INVALID_SLOT;
  }
  state->selected_weapon = slot;
  return PLAYER_GAMEPLAY_OK;
}

PlayerGameplayResult player_gameplay_select_item(PlayerGameplayStateStore *store,
                                                 PlayerId id, uint16_t slot) {
  PlayerGameplayState *state;
  PlayerGameplayResult result = player_gameplay_validate(store, id, &state);
  if (result != PLAYER_GAMEPLAY_OK) return result;
  if (slot != PLAYER_GAMEPLAY_SELECTION_NONE &&
      slot >= PLAYER_GAMEPLAY_ITEM_SLOTS) {
    return PLAYER_GAMEPLAY_ERROR_INVALID_SLOT;
  }
  state->selected_item = slot;
  return PLAYER_GAMEPLAY_OK;
}


static PlayerGameplayResult player_gameplay_cycle_selection(
    PlayerGameplayStateStore *store, PlayerId id, int direction, bool weapon) {
  PlayerGameplayState *state;
  PlayerGameplayResult result = player_gameplay_validate(store, id, &state);
  if (result != PLAYER_GAMEPLAY_OK) return result;
  if (direction != -1 && direction != 1)
    return PLAYER_GAMEPLAY_ERROR_INVALID_DIRECTION;

  const uint16_t capacity = weapon ? PLAYER_GAMEPLAY_WEAPON_SLOTS
                                   : PLAYER_GAMEPLAY_ITEM_SLOTS;
  const uint32_t *counts = weapon ? state->weapons : state->items;
  const uint16_t current = weapon ? state->selected_weapon
                                  : state->selected_item;
  int slot = current == PLAYER_GAMEPLAY_SELECTION_NONE
                 ? (direction > 0 ? -1 : (int)capacity)
                 : (int)current;
  for (uint16_t checked = 0; checked < capacity; ++checked) {
    slot += direction;
    if (slot < 0) slot = (int)capacity - 1;
    if (slot >= (int)capacity) slot = 0;
    if (counts[slot] != 0u) {
      if (weapon) state->selected_weapon = (uint16_t)slot;
      else state->selected_item = (uint16_t)slot;
      return PLAYER_GAMEPLAY_OK;
    }
  }
  if (weapon) state->selected_weapon = PLAYER_GAMEPLAY_SELECTION_NONE;
  else state->selected_item = PLAYER_GAMEPLAY_SELECTION_NONE;
  return PLAYER_GAMEPLAY_OK;
}

PlayerGameplayResult player_gameplay_cycle_weapon(PlayerGameplayStateStore *store,
                                                  PlayerId id, int direction) {
  return player_gameplay_cycle_selection(store, id, direction, true);
}

PlayerGameplayResult player_gameplay_cycle_item(PlayerGameplayStateStore *store,
                                                PlayerId id, int direction) {
  return player_gameplay_cycle_selection(store, id, direction, false);
}

PlayerGameplayResult player_gameplay_set_weapon_count(PlayerGameplayStateStore *store,
                                                      PlayerId id, uint16_t slot,
                                                      uint32_t count) {
  PlayerGameplayState *state;
  PlayerGameplayResult result = player_gameplay_validate(store, id, &state);
  if (result != PLAYER_GAMEPLAY_OK) return result;
  if (slot >= PLAYER_GAMEPLAY_WEAPON_SLOTS) return PLAYER_GAMEPLAY_ERROR_INVALID_SLOT;
  state->weapons[slot] = count;
  return PLAYER_GAMEPLAY_OK;
}

PlayerGameplayResult player_gameplay_add_weapon(PlayerGameplayStateStore *store,
                                                PlayerId id, uint16_t slot,
                                                uint32_t amount) {
  return player_gameplay_inventory_change(store, id, slot, amount, true, true);
}

PlayerGameplayResult player_gameplay_remove_weapon(PlayerGameplayStateStore *store,
                                                   PlayerId id, uint16_t slot,
                                                   uint32_t amount) {
  return player_gameplay_inventory_change(store, id, slot, amount, false, true);
}

PlayerGameplayResult player_gameplay_set_item_count(PlayerGameplayStateStore *store,
                                                    PlayerId id, uint16_t slot,
                                                    uint32_t count) {
  PlayerGameplayState *state;
  PlayerGameplayResult result = player_gameplay_validate(store, id, &state);
  if (result != PLAYER_GAMEPLAY_OK) return result;
  if (slot >= PLAYER_GAMEPLAY_ITEM_SLOTS) return PLAYER_GAMEPLAY_ERROR_INVALID_SLOT;
  state->items[slot] = count;
  return PLAYER_GAMEPLAY_OK;
}

PlayerGameplayResult player_gameplay_add_item(PlayerGameplayStateStore *store,
                                              PlayerId id, uint16_t slot,
                                              uint32_t amount) {
  return player_gameplay_inventory_change(store, id, slot, amount, true, false);
}

PlayerGameplayResult player_gameplay_remove_item(PlayerGameplayStateStore *store,
                                                 PlayerId id, uint16_t slot,
                                                 uint32_t amount) {
  return player_gameplay_inventory_change(store, id, slot, amount, false, false);
}

static PlayerGameplayResult player_gameplay_cycle_selection(
    PlayerGameplayStateStore *store, PlayerId id, int direction, bool weapon) {
  PlayerGameplayState *state;
  PlayerGameplayResult result = player_gameplay_validate(store, id, &state);
  if (result != PLAYER_GAMEPLAY_OK) return result;
  if (direction != -1 && direction != 1)
    return PLAYER_GAMEPLAY_ERROR_INVALID_DIRECTION;

  const uint16_t capacity = weapon ? PLAYER_GAMEPLAY_WEAPON_SLOTS
                                   : PLAYER_GAMEPLAY_ITEM_SLOTS;
  const uint32_t *counts = weapon ? state->weapons : state->items;
  const uint16_t current = weapon ? state->selected_weapon
                                  : state->selected_item;
  int slot = current == PLAYER_GAMEPLAY_SELECTION_NONE
                 ? (direction > 0 ? -1 : (int)capacity)
                 : (int)current;
  for (uint16_t checked = 0; checked < capacity; ++checked) {
    slot += direction;
    if (slot < 0) slot = (int)capacity - 1;
    if (slot >= (int)capacity) slot = 0;
    if (counts[slot] != 0u) {
      if (weapon) state->selected_weapon = (uint16_t)slot;
      else state->selected_item = (uint16_t)slot;
      return PLAYER_GAMEPLAY_OK;
    }
  }
  if (weapon) state->selected_weapon = PLAYER_GAMEPLAY_SELECTION_NONE;
  else state->selected_item = PLAYER_GAMEPLAY_SELECTION_NONE;
  return PLAYER_GAMEPLAY_OK;
}

PlayerGameplayResult player_gameplay_cycle_weapon(PlayerGameplayStateStore *store,
                                                  PlayerId id, int direction) {
  return player_gameplay_cycle_selection(store, id, direction, true);
}

PlayerGameplayResult player_gameplay_cycle_item(PlayerGameplayStateStore *store,
                                                PlayerId id, int direction) {
  return player_gameplay_cycle_selection(store, id, direction, false);
}
