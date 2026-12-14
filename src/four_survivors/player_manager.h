// Native four-player registry for Zombies Ate My Neighbors: Four Survivors.
//
// This module deliberately does not modify SNES WRAM, the original two-port
// movie format, SDL input, or the original P1/P2 player-page routines. It is
// an isolated runtime foundation; engine integration must go through explicit
// adapters after their invariants have been tested.
//
// Port code: libc only.

#ifndef FOUR_SURVIVORS_PLAYER_MANAGER_H
#define FOUR_SURVIVORS_PLAYER_MANAGER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define PLAYER_MANAGER_CAPACITY 4u
#define PLAYER_RUNTIME_NO_ADDRESS UINT16_MAX
#define PLAYER_RUNTIME_NO_THREAD (-1)

typedef enum {
  PLAYER_ID_P1 = 0,
  PLAYER_ID_P2 = 1,
  PLAYER_ID_P3 = 2,
  PLAYER_ID_P4 = 3
} PlayerId;

typedef enum {
  PLAYER_SLOT_UNREGISTERED = 0,
  PLAYER_SLOT_READY,
  PLAYER_SLOT_ACTIVE
} PlayerSlotState;

// These are native runtime references, not SNES WRAM addresses. The adapter
// that owns actor/page creation supplies them when activating a player.
typedef struct {
  uint16_t page;
  uint16_t actor_record;
  int16_t thread_slot;
} PlayerRuntimeBinding;

typedef struct {
  PlayerSlotState state;
  PlayerRuntimeBinding binding;
  uint32_t generation;
} PlayerRuntimeSlot;

typedef struct {
  PlayerRuntimeSlot slots[PLAYER_MANAGER_CAPACITY];
} PlayerManager;

// Reset all slots to UNREGISTERED and clear runtime references.
void player_manager_init(PlayerManager* manager);

// Register a stable identity. Registration creates a READY slot; it does not
// create an actor, allocate a scheduler thread, or claim a controller.
bool player_manager_register(PlayerManager* manager, PlayerId player);

// Unregister is permitted only from READY. Active players must be deactivated
// first so actor/thread teardown remains the responsibility of the adapter.
bool player_manager_unregister(PlayerManager* manager, PlayerId player);

// Activate a READY player with references supplied by the runtime adapter.
// UINT16_MAX and -1 are reserved as invalid references.
bool player_manager_activate(PlayerManager* manager, PlayerId player,
                             PlayerRuntimeBinding binding);

// Return an ACTIVE player to READY and clear its runtime references.
bool player_manager_deactivate(PlayerManager* manager, PlayerId player);

const PlayerRuntimeSlot* player_manager_get(const PlayerManager* manager,
                                            PlayerId player);
size_t player_manager_active_count(const PlayerManager* manager);
uint8_t player_manager_active_mask(const PlayerManager* manager);
bool player_manager_is_active(const PlayerManager* manager, PlayerId player);

#endif
