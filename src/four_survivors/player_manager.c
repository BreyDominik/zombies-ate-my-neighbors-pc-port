#include "four_survivors/player_manager.h"

static bool player_id_valid(PlayerId player) {
  return (unsigned)player < PLAYER_MANAGER_CAPACITY;
}

static PlayerRuntimeBinding empty_binding(void) {
  const PlayerRuntimeBinding binding = {
      .page = PLAYER_RUNTIME_NO_ADDRESS,
      .actor_record = PLAYER_RUNTIME_NO_ADDRESS,
      .thread_slot = PLAYER_RUNTIME_NO_THREAD,
  };
  return binding;
}

void player_manager_init(PlayerManager* manager) {
  if (manager == NULL) return;
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    manager->slots[i].state = PLAYER_SLOT_UNREGISTERED;
    manager->slots[i].binding = empty_binding();
    manager->slots[i].generation = 0;
  }
}

bool player_manager_register(PlayerManager* manager, PlayerId player) {
  if (manager == NULL || !player_id_valid(player)) return false;
  PlayerRuntimeSlot* slot = &manager->slots[player];
  if (slot->state != PLAYER_SLOT_UNREGISTERED) return false;

  slot->state = PLAYER_SLOT_READY;
  slot->binding = empty_binding();
  ++slot->generation;
  if (slot->generation == 0) ++slot->generation;
  return true;
}

bool player_manager_unregister(PlayerManager* manager, PlayerId player) {
  if (manager == NULL || !player_id_valid(player)) return false;
  PlayerRuntimeSlot* slot = &manager->slots[player];
  if (slot->state != PLAYER_SLOT_READY) return false;

  slot->state = PLAYER_SLOT_UNREGISTERED;
  slot->binding = empty_binding();
  return true;
}

bool player_manager_activate(PlayerManager* manager, PlayerId player,
                             PlayerRuntimeBinding binding) {
  if (manager == NULL || !player_id_valid(player)) return false;
  if (binding.page == PLAYER_RUNTIME_NO_ADDRESS ||
      binding.actor_record == PLAYER_RUNTIME_NO_ADDRESS ||
      binding.thread_slot < 0)
    return false;

  PlayerRuntimeSlot* slot = &manager->slots[player];
  if (slot->state != PLAYER_SLOT_READY) return false;
  slot->binding = binding;
  slot->state = PLAYER_SLOT_ACTIVE;
  return true;
}

bool player_manager_deactivate(PlayerManager* manager, PlayerId player) {
  if (manager == NULL || !player_id_valid(player)) return false;
  PlayerRuntimeSlot* slot = &manager->slots[player];
  if (slot->state != PLAYER_SLOT_ACTIVE) return false;

  slot->binding = empty_binding();
  slot->state = PLAYER_SLOT_READY;
  return true;
}

const PlayerRuntimeSlot* player_manager_get(const PlayerManager* manager,
                                            PlayerId player) {
  if (manager == NULL || !player_id_valid(player)) return NULL;
  return &manager->slots[player];
}

size_t player_manager_active_count(const PlayerManager* manager) {
  if (manager == NULL) return 0;
  size_t count = 0;
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i)
    if (manager->slots[i].state == PLAYER_SLOT_ACTIVE) ++count;
  return count;
}

uint8_t player_manager_active_mask(const PlayerManager* manager) {
  if (manager == NULL) return 0;
  uint8_t mask = 0;
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i)
    if (manager->slots[i].state == PLAYER_SLOT_ACTIVE)
      mask |= (uint8_t)(1u << i);
  return mask;
}

bool player_manager_is_active(const PlayerManager* manager, PlayerId player) {
  const PlayerRuntimeSlot* slot = player_manager_get(manager, player);
  return slot != NULL && slot->state == PLAYER_SLOT_ACTIVE;
}
