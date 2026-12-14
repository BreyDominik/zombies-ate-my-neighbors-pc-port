#ifndef ZAMN_FOUR_SURVIVORS_RUNTIME_BINDING_H
#define ZAMN_FOUR_SURVIVORS_RUNTIME_BINDING_H

#include "player_manager.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Audited legacy runtime handle geometry. These are offsets, not pointers. */
#define PLAYER_RUNTIME_LOW_THREAD_SLOTS 15u
#define PLAYER_RUNTIME_THREAD_SLOT_STRIDE 2u
#define PLAYER_RUNTIME_ACTOR_RECORD_BASE 0x185eu
#define PLAYER_RUNTIME_ACTOR_RECORD_STRIDE 0x14u
#define PLAYER_RUNTIME_ACTOR_RECORD_COUNT 32u

typedef struct {
  PlayerId player;
  uint8_t scheduler_slot; /* doubled byte offset returned by thread_spawn_low */
  uint16_t direct_page;   /* opaque direct-page address obtained from runtime */
  uint16_t actor_record;  /* WRAM offset of the player display record */
  uint16_t weapon_record; /* WRAM offset of the separate hand-weapon record */
  bool bound;
} PlayerRuntimeBinding;

typedef struct {
  PlayerRuntimeBinding players[PLAYER_MANAGER_CAPACITY];
} PlayerRuntimeRegistry;

typedef enum {
  PLAYER_RUNTIME_BINDING_OK = 0,
  PLAYER_RUNTIME_BINDING_ERROR_NULL_ARGUMENT,
  PLAYER_RUNTIME_BINDING_ERROR_INVALID_PLAYER,
  PLAYER_RUNTIME_BINDING_ERROR_INVALID_THREAD_SLOT,
  PLAYER_RUNTIME_BINDING_ERROR_INVALID_DIRECT_PAGE,
  PLAYER_RUNTIME_BINDING_ERROR_INVALID_ACTOR_RECORD,
  PLAYER_RUNTIME_BINDING_ERROR_ALREADY_BOUND,
  PLAYER_RUNTIME_BINDING_ERROR_HANDLE_IN_USE,
  PLAYER_RUNTIME_BINDING_ERROR_NOT_BOUND,
  PLAYER_RUNTIME_BINDING_ERROR_STALE_HANDLES
} PlayerRuntimeBindingResult;

void player_runtime_registry_init(PlayerRuntimeRegistry *registry);

/* Retain handles already allocated by the engine; performs no WRAM access. */
PlayerRuntimeBindingResult player_runtime_registry_bind(
    PlayerRuntimeRegistry *registry, PlayerId player, int scheduler_slot,
    uint16_t direct_page, uint16_t actor_record, uint16_t weapon_record);

/*
 * Call only after the engine has successfully torn down all four resources.
 * Exact matching prevents stale teardown from unbinding a newer instance.
 */
PlayerRuntimeBindingResult player_runtime_registry_unbind(
    PlayerRuntimeRegistry *registry, PlayerId player, int scheduler_slot,
    uint16_t direct_page, uint16_t actor_record, uint16_t weapon_record);

const PlayerRuntimeBinding *player_runtime_registry_get(
    const PlayerRuntimeRegistry *registry, PlayerId player);
size_t player_runtime_registry_bound_count(
    const PlayerRuntimeRegistry *registry);

/* Resolve a live engine handle to its logical player without deriving IDs. */
bool player_runtime_registry_resolve_scheduler_slot(
    const PlayerRuntimeRegistry *registry, int scheduler_slot,
    PlayerId *out_player);
bool player_runtime_registry_resolve_actor_record(
    const PlayerRuntimeRegistry *registry, uint16_t actor_record,
    PlayerId *out_player);


#ifdef __cplusplus
}
#endif

#endif
