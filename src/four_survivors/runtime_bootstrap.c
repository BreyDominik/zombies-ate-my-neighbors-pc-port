#include "runtime_bootstrap.h"

#include <string.h>

static bool player_valid(PlayerId player) {
  return (unsigned int)player < PLAYER_MANAGER_CAPACITY;
}

static bool ops_valid(PlayerRuntimeBootstrapOps ops) {
  return ops.create != NULL && ops.destroy != NULL;
}

bool player_runtime_bootstrap_init(
    PlayerRuntimeBootstrap *bootstrap, FourSurvivorsSession *session,
    PlayerRuntimeRegistry *registry, PlayerRuntimeBootstrapOps ops,
    void *engine_context) {
  if (bootstrap == NULL || session == NULL || registry == NULL ||
      !ops_valid(ops))
    return false;
  memset(bootstrap, 0, sizeof *bootstrap);
  bootstrap->session = session;
  bootstrap->registry = registry;
  bootstrap->ops = ops;
  bootstrap->engine_context = engine_context;
  return true;
}

static PlayerRuntimeBootstrapResult unregister_after_failed_start(
    PlayerRuntimeBootstrap *bootstrap, PlayerId player,
    PlayerRuntimeBootstrapSlot *slot) {
  if (bootstrap->ops.destroy(bootstrap->engine_context, player,
                             &slot->handles))
    slot->engine_live = false;
  else
    return PLAYER_RUNTIME_BOOTSTRAP_ERROR_ENGINE_TEARDOWN_PENDING;

  if (four_survivors_session_unregister_player(bootstrap->session, player) !=
      FOUR_SURVIVORS_SESSION_OK)
    return PLAYER_RUNTIME_BOOTSTRAP_ERROR_SESSION_TEARDOWN;
  memset(slot, 0, sizeof *slot);
  return PLAYER_RUNTIME_BOOTSTRAP_ERROR_BINDING_REJECTED;
}

PlayerRuntimeBootstrapResult player_runtime_bootstrap_start(
    PlayerRuntimeBootstrap *bootstrap, PlayerId player,
    uint64_t initial_score, uint32_t initial_lives, uint32_t initial_health) {
  if (bootstrap == NULL || bootstrap->session == NULL ||
      bootstrap->registry == NULL || !ops_valid(bootstrap->ops))
    return PLAYER_RUNTIME_BOOTSTRAP_ERROR_NULL_ARGUMENT;
  if (!player_valid(player))
    return PLAYER_RUNTIME_BOOTSTRAP_ERROR_INVALID_PLAYER;

  PlayerRuntimeBootstrapSlot *slot = &bootstrap->slots[player];
  if (slot->registered || slot->engine_live || slot->bound || slot->active)
    return PLAYER_RUNTIME_BOOTSTRAP_ERROR_ALREADY_STARTED;

  if (four_survivors_session_register_player(
          bootstrap->session, player, initial_score, initial_lives,
          initial_health) != FOUR_SURVIVORS_SESSION_OK)
    return PLAYER_RUNTIME_BOOTSTRAP_ERROR_SESSION_REJECTED;
  slot->registered = true;

  PlayerRuntimeHandles handles = {0};
  if (!bootstrap->ops.create(bootstrap->engine_context, player, &handles)) {
    if (four_survivors_session_unregister_player(bootstrap->session, player) !=
        FOUR_SURVIVORS_SESSION_OK)
      return PLAYER_RUNTIME_BOOTSTRAP_ERROR_SESSION_TEARDOWN;
    memset(slot, 0, sizeof *slot);
    return PLAYER_RUNTIME_BOOTSTRAP_ERROR_ENGINE_CREATE;
  }

  slot->handles = handles;
  slot->engine_live = true;
  if (player_runtime_registry_bind(
          bootstrap->registry, player, handles.scheduler_slot,
          handles.direct_page, handles.actor_record,
          handles.weapon_record) != PLAYER_RUNTIME_BINDING_OK)
    return unregister_after_failed_start(bootstrap, player, slot);
  slot->bound = true;

  if (four_survivors_session_activate_player(bootstrap->session, player) !=
      FOUR_SURVIVORS_SESSION_OK) {
    const PlayerRuntimeBootstrapResult stopped =
        player_runtime_bootstrap_stop(bootstrap, player);
    return stopped == PLAYER_RUNTIME_BOOTSTRAP_OK
               ? PLAYER_RUNTIME_BOOTSTRAP_ERROR_SESSION_REJECTED
               : stopped;
  }
  slot->active = true;
  return PLAYER_RUNTIME_BOOTSTRAP_OK;
}

PlayerRuntimeBootstrapResult player_runtime_bootstrap_stop(
    PlayerRuntimeBootstrap *bootstrap, PlayerId player) {
  if (bootstrap == NULL || bootstrap->session == NULL ||
      bootstrap->registry == NULL || !ops_valid(bootstrap->ops))
    return PLAYER_RUNTIME_BOOTSTRAP_ERROR_NULL_ARGUMENT;
  if (!player_valid(player))
    return PLAYER_RUNTIME_BOOTSTRAP_ERROR_INVALID_PLAYER;
  PlayerRuntimeBootstrapSlot *slot = &bootstrap->slots[player];
  if (!slot->registered && !slot->engine_live && !slot->bound && !slot->active)
    return PLAYER_RUNTIME_BOOTSTRAP_ERROR_NOT_STARTED;

  if (slot->active) {
    if (four_survivors_session_deactivate_player(bootstrap->session, player) !=
        FOUR_SURVIVORS_SESSION_OK)
      return PLAYER_RUNTIME_BOOTSTRAP_ERROR_SESSION_TEARDOWN;
    slot->active = false;
  }

  if (slot->engine_live) {
    if (!bootstrap->ops.destroy(bootstrap->engine_context, player,
                                &slot->handles))
      return PLAYER_RUNTIME_BOOTSTRAP_ERROR_ENGINE_TEARDOWN_PENDING;
    slot->engine_live = false;
  }

  if (slot->bound) {
    const PlayerRuntimeBindingResult result =
        player_runtime_registry_unbind(
            bootstrap->registry, player, slot->handles.scheduler_slot,
            slot->handles.direct_page, slot->handles.actor_record,
            slot->handles.weapon_record);
    if (result != PLAYER_RUNTIME_BINDING_OK)
      return PLAYER_RUNTIME_BOOTSTRAP_ERROR_BINDING_STALE;
    slot->bound = false;
  }

  if (slot->registered) {
    if (four_survivors_session_unregister_player(bootstrap->session, player) !=
        FOUR_SURVIVORS_SESSION_OK)
      return PLAYER_RUNTIME_BOOTSTRAP_ERROR_SESSION_TEARDOWN;
    slot->registered = false;
  }

  memset(slot, 0, sizeof *slot);
  return PLAYER_RUNTIME_BOOTSTRAP_OK;
}

const PlayerRuntimeBootstrapSlot *player_runtime_bootstrap_get(
    const PlayerRuntimeBootstrap *bootstrap, PlayerId player) {
  if (bootstrap == NULL || !player_valid(player)) return NULL;
  const PlayerRuntimeBootstrapSlot *slot = &bootstrap->slots[player];
  return slot->registered || slot->engine_live || slot->bound || slot->active
             ? slot
             : NULL;
}

size_t player_runtime_bootstrap_live_count(
    const PlayerRuntimeBootstrap *bootstrap) {
  if (bootstrap == NULL) return 0u;
  size_t count = 0u;
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i)
    if (bootstrap->slots[i].registered || bootstrap->slots[i].engine_live ||
        bootstrap->slots[i].bound || bootstrap->slots[i].active)
      ++count;
  return count;
}
