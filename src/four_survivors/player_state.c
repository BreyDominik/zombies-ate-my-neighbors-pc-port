#include "player_state.h"

#include <stddef.h>

static bool player_state_id_is_valid(PlayerId id) {
  return (unsigned int)id < PLAYER_MANAGER_CAPACITY;
}

static PlayerState *player_state_find(PlayerStateStore *store, PlayerId id) {
  PlayerState *state;

  if (store == NULL || !player_state_id_is_valid(id)) {
    return NULL;
  }

  state = &store->slots[(size_t)id];
  return state->initialized ? state : NULL;
}

void player_state_store_init(PlayerStateStore *store) {
  size_t i;

  if (store == NULL) {
    return;
  }

  for (i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    store->slots[i].score = 0u;
    store->slots[i].lives = 0u;
    store->slots[i].initialized = false;
  }
}

PlayerStateResult player_state_initialize(PlayerStateStore *store, PlayerId id,
                                          uint64_t initial_score,
                                          uint32_t initial_lives) {
  PlayerState *state;

  if (store == NULL) {
    return PLAYER_STATE_ERROR_NULL_ARGUMENT;
  }
  if (!player_state_id_is_valid(id)) {
    return PLAYER_STATE_ERROR_INVALID_ID;
  }

  state = &store->slots[(size_t)id];
  if (state->initialized) {
    return PLAYER_STATE_ERROR_ALREADY_INITIALIZED;
  }

  state->score = initial_score;
  state->lives = initial_lives;
  state->initialized = true;
  return PLAYER_STATE_OK;
}

PlayerStateResult player_state_clear(PlayerStateStore *store, PlayerId id) {
  PlayerState *state;

  if (store == NULL) {
    return PLAYER_STATE_ERROR_NULL_ARGUMENT;
  }
  if (!player_state_id_is_valid(id)) {
    return PLAYER_STATE_ERROR_INVALID_ID;
  }

  state = player_state_find(store, id);
  if (state == NULL) {
    return PLAYER_STATE_ERROR_NOT_INITIALIZED;
  }

  state->score = 0u;
  state->lives = 0u;
  state->initialized = false;
  return PLAYER_STATE_OK;
}

const PlayerState *player_state_get(const PlayerStateStore *store, PlayerId id) {
  const PlayerState *state;

  if (store == NULL || !player_state_id_is_valid(id)) {
    return NULL;
  }

  state = &store->slots[(size_t)id];
  return state->initialized ? state : NULL;
}

PlayerStateResult player_state_set_score(PlayerStateStore *store, PlayerId id,
                                         uint64_t score) {
  PlayerState *state;

  if (store == NULL) {
    return PLAYER_STATE_ERROR_NULL_ARGUMENT;
  }
  if (!player_state_id_is_valid(id)) {
    return PLAYER_STATE_ERROR_INVALID_ID;
  }

  state = player_state_find(store, id);
  if (state == NULL) {
    return PLAYER_STATE_ERROR_NOT_INITIALIZED;
  }

  state->score = score;
  return PLAYER_STATE_OK;
}

PlayerStateResult player_state_add_score(PlayerStateStore *store, PlayerId id,
                                         uint64_t amount) {
  PlayerState *state;

  if (store == NULL) {
    return PLAYER_STATE_ERROR_NULL_ARGUMENT;
  }
  if (!player_state_id_is_valid(id)) {
    return PLAYER_STATE_ERROR_INVALID_ID;
  }

  state = player_state_find(store, id);
  if (state == NULL) {
    return PLAYER_STATE_ERROR_NOT_INITIALIZED;
  }
  if (UINT64_MAX - state->score < amount) {
    return PLAYER_STATE_ERROR_SCORE_OVERFLOW;
  }

  state->score += amount;
  return PLAYER_STATE_OK;
}

PlayerStateResult player_state_set_lives(PlayerStateStore *store, PlayerId id,
                                         uint32_t lives) {
  PlayerState *state;

  if (store == NULL) {
    return PLAYER_STATE_ERROR_NULL_ARGUMENT;
  }
  if (!player_state_id_is_valid(id)) {
    return PLAYER_STATE_ERROR_INVALID_ID;
  }

  state = player_state_find(store, id);
  if (state == NULL) {
    return PLAYER_STATE_ERROR_NOT_INITIALIZED;
  }

  state->lives = lives;
  return PLAYER_STATE_OK;
}

PlayerStateResult player_state_gain_lives(PlayerStateStore *store, PlayerId id,
                                          uint32_t amount) {
  PlayerState *state;

  if (store == NULL) {
    return PLAYER_STATE_ERROR_NULL_ARGUMENT;
  }
  if (!player_state_id_is_valid(id)) {
    return PLAYER_STATE_ERROR_INVALID_ID;
  }

  state = player_state_find(store, id);
  if (state == NULL) {
    return PLAYER_STATE_ERROR_NOT_INITIALIZED;
  }
  if (UINT32_MAX - state->lives < amount) {
    return PLAYER_STATE_ERROR_LIVES_OVERFLOW;
  }

  state->lives += amount;
  return PLAYER_STATE_OK;
}

PlayerStateResult player_state_lose_life(PlayerStateStore *store, PlayerId id) {
  PlayerState *state;

  if (store == NULL) {
    return PLAYER_STATE_ERROR_NULL_ARGUMENT;
  }
  if (!player_state_id_is_valid(id)) {
    return PLAYER_STATE_ERROR_INVALID_ID;
  }

  state = player_state_find(store, id);
  if (state == NULL) {
    return PLAYER_STATE_ERROR_NOT_INITIALIZED;
  }
  if (state->lives == 0u) {
    return PLAYER_STATE_ERROR_NO_LIVES;
  }

  --state->lives;
  return PLAYER_STATE_OK;
}
