#ifndef ZAMN_FOUR_SURVIVORS_PLAYER_MANAGER_H
#define ZAMN_FOUR_SURVIVORS_PLAYER_MANAGER_H

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PLAYER_MANAGER_CAPACITY 4u

/* Stable logical IDs; independent of controller enumeration order. */
typedef enum {
  PLAYER_ID_P1 = 0,
  PLAYER_ID_P2 = 1,
  PLAYER_ID_P3 = 2,
  PLAYER_ID_P4 = 3
} PlayerId;

typedef enum {
  PLAYER_LIFECYCLE_UNREGISTERED = 0,
  PLAYER_LIFECYCLE_READY,
  PLAYER_LIFECYCLE_ACTIVE
} PlayerLifecycleState;

typedef struct {
  PlayerId id;
  PlayerLifecycleState state;
  bool registered;
} Player;

/* No internal synchronization: callers must serialize access to each manager. */
typedef struct {
  Player slots[PLAYER_MANAGER_CAPACITY];
} PlayerManager;

typedef enum {
  PLAYER_MANAGER_OK = 0,
  PLAYER_MANAGER_ERROR_NULL_ARGUMENT,
  PLAYER_MANAGER_ERROR_INVALID_ID,
  PLAYER_MANAGER_ERROR_ALREADY_REGISTERED,
  PLAYER_MANAGER_ERROR_NOT_REGISTERED,
  PLAYER_MANAGER_ERROR_INVALID_STATE
} PlayerManagerResult;

void player_manager_init(PlayerManager *manager);
PlayerManagerResult player_manager_register(PlayerManager *manager, PlayerId id);
PlayerManagerResult player_manager_unregister(PlayerManager *manager, PlayerId id);
PlayerManagerResult player_manager_activate(PlayerManager *manager, PlayerId id);
PlayerManagerResult player_manager_deactivate(PlayerManager *manager, PlayerId id);
const Player *player_manager_get(const PlayerManager *manager, PlayerId id);
size_t player_manager_registered_count(const PlayerManager *manager);
size_t player_manager_active_count(const PlayerManager *manager);

/* Copy IDs in stable P1-to-P4 order; return the number of IDs written. */
size_t player_manager_copy_registered_ids(const PlayerManager *manager,
                                          PlayerId *out_ids, size_t capacity);
size_t player_manager_copy_active_ids(const PlayerManager *manager,
                                      PlayerId *out_ids, size_t capacity);

#ifdef __cplusplus
}
#endif

#endif
