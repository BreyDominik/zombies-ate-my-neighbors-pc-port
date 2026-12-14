#ifndef ZAMN_FOUR_SURVIVORS_RUNTIME_BOOTSTRAP_H
#define ZAMN_FOUR_SURVIVORS_RUNTIME_BOOTSTRAP_H

#include "runtime_binding.h"
#include "session.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  int scheduler_slot;
  uint16_t direct_page;
  uint16_t actor_record;
  uint16_t weapon_record;
} PlayerRuntimeHandles;

/*
 * The engine adapter must make create atomic: false means it retained no
 * scheduler, direct-page or actor resources. destroy returns true only after
 * all four handles have been successfully released.
 */
typedef struct {
  bool (*create)(void *context, PlayerId player,
                 PlayerRuntimeHandles *handles);
  bool (*destroy)(void *context, PlayerId player,
                  const PlayerRuntimeHandles *handles);
} PlayerRuntimeBootstrapOps;

typedef struct {
  bool registered;
  bool engine_live;
  bool bound;
  bool active;
  PlayerRuntimeHandles handles;
} PlayerRuntimeBootstrapSlot;

typedef struct {
  FourSurvivorsSession *session;
  PlayerRuntimeRegistry *registry;
  PlayerRuntimeBootstrapOps ops;
  void *engine_context;
  PlayerRuntimeBootstrapSlot slots[PLAYER_MANAGER_CAPACITY];
} PlayerRuntimeBootstrap;

typedef enum {
  PLAYER_RUNTIME_BOOTSTRAP_OK = 0,
  PLAYER_RUNTIME_BOOTSTRAP_ERROR_NULL_ARGUMENT,
  PLAYER_RUNTIME_BOOTSTRAP_ERROR_INVALID_PLAYER,
  PLAYER_RUNTIME_BOOTSTRAP_ERROR_ALREADY_STARTED,
  PLAYER_RUNTIME_BOOTSTRAP_ERROR_NOT_STARTED,
  PLAYER_RUNTIME_BOOTSTRAP_ERROR_SESSION_REJECTED,
  PLAYER_RUNTIME_BOOTSTRAP_ERROR_ENGINE_CREATE,
  PLAYER_RUNTIME_BOOTSTRAP_ERROR_BINDING_REJECTED,
  PLAYER_RUNTIME_BOOTSTRAP_ERROR_ENGINE_TEARDOWN_PENDING,
  PLAYER_RUNTIME_BOOTSTRAP_ERROR_BINDING_STALE,
  PLAYER_RUNTIME_BOOTSTRAP_ERROR_SESSION_TEARDOWN
} PlayerRuntimeBootstrapResult;

/* Session and registry must already be initialized and outlive this object. */
bool player_runtime_bootstrap_init(
    PlayerRuntimeBootstrap *bootstrap, FourSurvivorsSession *session,
    PlayerRuntimeRegistry *registry, PlayerRuntimeBootstrapOps ops,
    void *engine_context);

PlayerRuntimeBootstrapResult player_runtime_bootstrap_start(
    PlayerRuntimeBootstrap *bootstrap, PlayerId player,
    uint64_t initial_score, uint32_t initial_lives, uint32_t initial_health);

/*
 * Idempotent only after a completed stop. If engine destruction fails, the
 * slot and registry binding remain available so the caller can retry safely.
 */
PlayerRuntimeBootstrapResult player_runtime_bootstrap_stop(
    PlayerRuntimeBootstrap *bootstrap, PlayerId player);

const PlayerRuntimeBootstrapSlot *player_runtime_bootstrap_get(
    const PlayerRuntimeBootstrap *bootstrap, PlayerId player);
size_t player_runtime_bootstrap_live_count(
    const PlayerRuntimeBootstrap *bootstrap);

#ifdef __cplusplus
}
#endif

#endif
