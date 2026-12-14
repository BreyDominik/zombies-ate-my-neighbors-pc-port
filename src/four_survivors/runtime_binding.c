#include "runtime_binding.h"

#include <string.h>

static bool player_valid(PlayerId player) {
  return (unsigned)player < PLAYER_MANAGER_CAPACITY;
}

static bool thread_slot_valid(int slot) {
  return slot >= 0 &&
         slot < (int)(PLAYER_RUNTIME_LOW_THREAD_SLOTS *
                      PLAYER_RUNTIME_THREAD_SLOT_STRIDE) &&
         slot % (int)PLAYER_RUNTIME_THREAD_SLOT_STRIDE == 0;
}

static bool direct_page_valid(uint16_t direct_page) {
  /* The port's direct-page words are 16-bit aligned; the address is opaque. */
  return (direct_page & 1u) == 0;
}

static bool actor_record_valid(uint16_t actor_record) {
  if (actor_record < PLAYER_RUNTIME_ACTOR_RECORD_BASE) return false;
  const uint16_t relative =
      (uint16_t)(actor_record - PLAYER_RUNTIME_ACTOR_RECORD_BASE);
  return relative % PLAYER_RUNTIME_ACTOR_RECORD_STRIDE == 0 &&
         relative / PLAYER_RUNTIME_ACTOR_RECORD_STRIDE <
             PLAYER_RUNTIME_ACTOR_RECORD_COUNT;
}

void player_runtime_registry_init(PlayerRuntimeRegistry *registry) {
  if (registry == NULL) return;
  memset(registry, 0, sizeof *registry);
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i)
    registry->players[i].player = (PlayerId)i;
}

const PlayerRuntimeBinding *player_runtime_registry_get(
    const PlayerRuntimeRegistry *registry, PlayerId player) {
  if (registry == NULL || !player_valid(player)) return NULL;
  const PlayerRuntimeBinding *binding = &registry->players[player];
  return binding->bound ? binding : NULL;
}

size_t player_runtime_registry_bound_count(
    const PlayerRuntimeRegistry *registry) {
  if (registry == NULL) return 0;
  size_t count = 0;
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i)
    if (registry->players[i].bound) ++count;
  return count;
}

bool player_runtime_registry_resolve_scheduler_slot(
    const PlayerRuntimeRegistry *registry, int scheduler_slot,
    PlayerId *out_player) {
  if (registry == NULL || out_player == NULL || !thread_slot_valid(scheduler_slot))
    return false;

  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    const PlayerRuntimeBinding *binding = &registry->players[i];
    if (binding->bound && binding->scheduler_slot == (uint8_t)scheduler_slot) {
      *out_player = binding->player;
      return true;
    }
  }
  return false;
}

bool player_runtime_registry_resolve_actor_record(
    const PlayerRuntimeRegistry *registry, uint16_t actor_record,
    PlayerId *out_player) {
  if (registry == NULL || out_player == NULL ||
      !actor_record_valid(actor_record))
    return false;

  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    const PlayerRuntimeBinding *binding = &registry->players[i];
    if (binding->bound &&
        (binding->actor_record == actor_record ||
         binding->weapon_record == actor_record)) {
      *out_player = binding->player;
      return true;
    }
  }
  return false;
}

PlayerRuntimeBindingResult player_runtime_registry_bind(
    PlayerRuntimeRegistry *registry, PlayerId player, int scheduler_slot,
    uint16_t direct_page, uint16_t actor_record, uint16_t weapon_record) {
  if (registry == NULL) return PLAYER_RUNTIME_BINDING_ERROR_NULL_ARGUMENT;
  if (!player_valid(player))
    return PLAYER_RUNTIME_BINDING_ERROR_INVALID_PLAYER;
  if (!thread_slot_valid(scheduler_slot))
    return PLAYER_RUNTIME_BINDING_ERROR_INVALID_THREAD_SLOT;
  if (!direct_page_valid(direct_page))
    return PLAYER_RUNTIME_BINDING_ERROR_INVALID_DIRECT_PAGE;
  if (!actor_record_valid(actor_record) || !actor_record_valid(weapon_record) ||
      actor_record == weapon_record)
    return PLAYER_RUNTIME_BINDING_ERROR_INVALID_ACTOR_RECORD;
  if (registry->players[player].bound)
    return PLAYER_RUNTIME_BINDING_ERROR_ALREADY_BOUND;

  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    const PlayerRuntimeBinding *other = &registry->players[i];
    if (!other->bound) continue;
    if (other->scheduler_slot == (uint8_t)scheduler_slot ||
        other->direct_page == direct_page ||
        other->actor_record == actor_record ||
        other->weapon_record == actor_record ||
        other->actor_record == weapon_record ||
        other->weapon_record == weapon_record)
      return PLAYER_RUNTIME_BINDING_ERROR_HANDLE_IN_USE;
  }

  PlayerRuntimeBinding *binding = &registry->players[player];
  binding->player = player;
  binding->scheduler_slot = (uint8_t)scheduler_slot;
  binding->direct_page = direct_page;
  binding->actor_record = actor_record;
  binding->weapon_record = weapon_record;
  binding->bound = true;
  return PLAYER_RUNTIME_BINDING_OK;
}

PlayerRuntimeBindingResult player_runtime_registry_unbind(
    PlayerRuntimeRegistry *registry, PlayerId player, int scheduler_slot,
    uint16_t direct_page, uint16_t actor_record, uint16_t weapon_record) {
  if (registry == NULL) return PLAYER_RUNTIME_BINDING_ERROR_NULL_ARGUMENT;
  if (!player_valid(player))
    return PLAYER_RUNTIME_BINDING_ERROR_INVALID_PLAYER;
  PlayerRuntimeBinding *binding = &registry->players[player];
  if (!binding->bound) return PLAYER_RUNTIME_BINDING_ERROR_NOT_BOUND;
  if (scheduler_slot != (int)binding->scheduler_slot ||
      direct_page != binding->direct_page ||
      actor_record != binding->actor_record ||
      weapon_record != binding->weapon_record)
    return PLAYER_RUNTIME_BINDING_ERROR_STALE_HANDLES;

  binding->bound = false;
  binding->scheduler_slot = 0;
  binding->direct_page = 0;
  binding->actor_record = 0;
  binding->weapon_record = 0;
  return PLAYER_RUNTIME_BINDING_OK;
}
