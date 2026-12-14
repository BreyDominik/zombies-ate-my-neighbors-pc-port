#ifndef ZAMN_FOUR_SURVIVORS_SELECTION_CYCLE_H
#define ZAMN_FOUR_SURVIVORS_SELECTION_CYCLE_H

#include "player_manager.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SELECTION_CYCLE_CHANNEL_COUNT 2u
#define SELECTION_CYCLE_WEAPON 0u
#define SELECTION_CYCLE_ITEM 1u
#define SELECTION_CYCLE_TTL_FRAMES 12u
#define SELECTION_CYCLE_MAX_PENDING 3

typedef struct {
  int8_t steps[PLAYER_MANAGER_CAPACITY][SELECTION_CYCLE_CHANNEL_COUNT];
  uint8_t ttl[PLAYER_MANAGER_CAPACITY];
} SelectionCycleQueue;

typedef enum {
  SELECTION_CYCLE_OK = 0,
  SELECTION_CYCLE_ERROR_NULL_ARGUMENT,
  SELECTION_CYCLE_ERROR_INVALID_PLAYER,
  SELECTION_CYCLE_ERROR_INVALID_CHANNEL,
  SELECTION_CYCLE_ERROR_INVALID_DIRECTION,
  SELECTION_CYCLE_ERROR_INVALID_SNAPSHOT
} SelectionCycleResult;

/* No internal synchronization: callers must serialize access. */
void selection_cycle_init(SelectionCycleQueue *queue);

/* direction must be exactly -1 or +1. Requests saturate at +/-3. */
SelectionCycleResult selection_cycle_request(SelectionCycleQueue *queue,
                                             PlayerId player,
                                             unsigned int channel,
                                             int direction);

/* Clear pending requests and expiry for one logical player. */
SelectionCycleResult selection_cycle_clear_player(SelectionCycleQueue *queue,
                                                   PlayerId player);

/* Age once per game frame. Expiry clears both channels for that player. */
SelectionCycleResult selection_cycle_age(SelectionCycleQueue *queue);

/* Return the signed pending count, or zero for invalid arguments. */
int selection_cycle_pending(const SelectionCycleQueue *queue, PlayerId player,
                            unsigned int channel);

/* Consume one pending step, returning -1, 0 or +1. */
int selection_cycle_take(SelectionCycleQueue *queue, PlayerId player,
                         unsigned int channel);

/* Snapshot/restore only pending steps, matching legacy save/restore semantics. */
void selection_cycle_save(const SelectionCycleQueue *queue,
                          int8_t out_steps[PLAYER_MANAGER_CAPACITY]
                                          [SELECTION_CYCLE_CHANNEL_COUNT]);
SelectionCycleResult selection_cycle_restore(
    SelectionCycleQueue *queue,
    const int8_t steps[PLAYER_MANAGER_CAPACITY]
                      [SELECTION_CYCLE_CHANNEL_COUNT]);

#ifdef __cplusplus
}
#endif

#endif
