#include "player_manager.h"

static bool player_id_is_valid(PlayerId id) {
  return (unsigned int)id < PLAYER_MANAGER_CAPACITY;
}

void player_manager_init(PlayerManager *manager) {
  size_t i;

  if (manager == NULL) {
    return;
  }

  for (i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    manager->slots[i].id = (PlayerId)i;
    manager->slots[i].state = PLAYER_LIFECYCLE_UNREGISTERED;
    manager->slots[i].registered = false;
  }
}

PlayerManagerResult player_manager_register(PlayerManager *manager, PlayerId id) {
  Player *player;

  if (manager == NULL) {
    return PLAYER_MANAGER_ERROR_NULL_ARGUMENT;
  }
  if (!player_id_is_valid(id)) {
    return PLAYER_MANAGER_ERROR_INVALID_ID;
  }

  player = &manager->slots[(size_t)id];
  if (player->registered) {
    return PLAYER_MANAGER_ERROR_ALREADY_REGISTERED;
  }

  player->registered = true;
  player->state = PLAYER_LIFECYCLE_READY;
  return PLAYER_MANAGER_OK;
}

PlayerManagerResult player_manager_unregister(PlayerManager *manager, PlayerId id) {
  Player *player;

  if (manager == NULL) {
    return PLAYER_MANAGER_ERROR_NULL_ARGUMENT;
  }
  if (!player_id_is_valid(id)) {
    return PLAYER_MANAGER_ERROR_INVALID_ID;
  }

  player = &manager->slots[(size_t)id];
  if (!player->registered) {
    return PLAYER_MANAGER_ERROR_NOT_REGISTERED;
  }
  if (player->state == PLAYER_LIFECYCLE_ACTIVE) {
    return PLAYER_MANAGER_ERROR_INVALID_STATE;
  }

  player->registered = false;
  player->state = PLAYER_LIFECYCLE_UNREGISTERED;
  return PLAYER_MANAGER_OK;
}

PlayerManagerResult player_manager_activate(PlayerManager *manager, PlayerId id) {
  Player *player;

  if (manager == NULL) {
    return PLAYER_MANAGER_ERROR_NULL_ARGUMENT;
  }
  if (!player_id_is_valid(id)) {
    return PLAYER_MANAGER_ERROR_INVALID_ID;
  }

  player = &manager->slots[(size_t)id];
  if (!player->registered) {
    return PLAYER_MANAGER_ERROR_NOT_REGISTERED;
  }
  if (player->state != PLAYER_LIFECYCLE_READY) {
    return PLAYER_MANAGER_ERROR_INVALID_STATE;
  }

  player->state = PLAYER_LIFECYCLE_ACTIVE;
  return PLAYER_MANAGER_OK;
}

PlayerManagerResult player_manager_deactivate(PlayerManager *manager, PlayerId id) {
  Player *player;

  if (manager == NULL) {
    return PLAYER_MANAGER_ERROR_NULL_ARGUMENT;
  }
  if (!player_id_is_valid(id)) {
    return PLAYER_MANAGER_ERROR_INVALID_ID;
  }

  player = &manager->slots[(size_t)id];
  if (!player->registered) {
    return PLAYER_MANAGER_ERROR_NOT_REGISTERED;
  }
  if (player->state != PLAYER_LIFECYCLE_ACTIVE) {
    return PLAYER_MANAGER_ERROR_INVALID_STATE;
  }

  player->state = PLAYER_LIFECYCLE_READY;
  return PLAYER_MANAGER_OK;
}

const Player *player_manager_get(const PlayerManager *manager, PlayerId id) {
  const Player *player;

  if (manager == NULL || !player_id_is_valid(id)) {
    return NULL;
  }

  player = &manager->slots[(size_t)id];
  return player->registered ? player : NULL;
}

size_t player_manager_registered_count(const PlayerManager *manager) {
  size_t i;
  size_t count = 0;

  if (manager == NULL) {
    return 0;
  }

  for (i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    if (manager->slots[i].registered) {
      ++count;
    }
  }
  return count;
}

size_t player_manager_active_count(const PlayerManager *manager) {
  size_t i;
  size_t count = 0;

  if (manager == NULL) {
    return 0;
  }

  for (i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    if (manager->slots[i].registered &&
        manager->slots[i].state == PLAYER_LIFECYCLE_ACTIVE) {
      ++count;
    }
  }
  return count;
}

size_t player_manager_copy_registered_ids(const PlayerManager *manager,
                                          PlayerId *out_ids, size_t capacity) {
  size_t i;
  size_t written = 0;

  if (manager == NULL || out_ids == NULL) {
    return 0;
  }

  for (i = 0; i < PLAYER_MANAGER_CAPACITY && written < capacity; ++i) {
    if (manager->slots[i].registered) {
      out_ids[written] = manager->slots[i].id;
      ++written;
    }
  }

  return written;
}

size_t player_manager_copy_active_ids(const PlayerManager *manager,
                                      PlayerId *out_ids, size_t capacity) {
  size_t i;
  size_t written = 0;

  if (manager == NULL || out_ids == NULL) {
    return 0;
  }

  for (i = 0; i < PLAYER_MANAGER_CAPACITY && written < capacity; ++i) {
    if (manager->slots[i].registered &&
        manager->slots[i].state == PLAYER_LIFECYCLE_ACTIVE) {
      out_ids[written] = manager->slots[i].id;
      ++written;
    }
  }

  return written;
}
