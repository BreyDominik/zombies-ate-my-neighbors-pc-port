#include "selection_cycle.h"

#include <stddef.h>
#include <string.h>

static bool player_valid(PlayerId player) {
  return (unsigned int)player < PLAYER_MANAGER_CAPACITY;
}

static bool channel_valid(unsigned int channel) {
  return channel < SELECTION_CYCLE_CHANNEL_COUNT;
}

void selection_cycle_init(SelectionCycleQueue *queue) {
  if (queue == NULL) return;
  memset(queue, 0, sizeof *queue);
}

SelectionCycleResult selection_cycle_request(SelectionCycleQueue *queue,
                                             PlayerId player,
                                             unsigned int channel,
                                             int direction) {
  int value;
  if (queue == NULL) return SELECTION_CYCLE_ERROR_NULL_ARGUMENT;
  if (!player_valid(player)) return SELECTION_CYCLE_ERROR_INVALID_PLAYER;
  if (!channel_valid(channel)) return SELECTION_CYCLE_ERROR_INVALID_CHANNEL;
  if (direction != -1 && direction != 1)
    return SELECTION_CYCLE_ERROR_INVALID_DIRECTION;

  value = queue->steps[(size_t)player][channel] + direction;
  if (value > SELECTION_CYCLE_MAX_PENDING)
    value = SELECTION_CYCLE_MAX_PENDING;
  if (value < -SELECTION_CYCLE_MAX_PENDING)
    value = -SELECTION_CYCLE_MAX_PENDING;
  queue->steps[(size_t)player][channel] = (int8_t)value;
  queue->ttl[(size_t)player] = SELECTION_CYCLE_TTL_FRAMES;
  return SELECTION_CYCLE_OK;
}

SelectionCycleResult selection_cycle_clear_player(SelectionCycleQueue *queue,
                                                   PlayerId player) {
  if (queue == NULL) return SELECTION_CYCLE_ERROR_NULL_ARGUMENT;
  if (!player_valid(player)) return SELECTION_CYCLE_ERROR_INVALID_PLAYER;
  queue->steps[(size_t)player][SELECTION_CYCLE_WEAPON] = 0;
  queue->steps[(size_t)player][SELECTION_CYCLE_ITEM] = 0;
  queue->ttl[(size_t)player] = 0;
  return SELECTION_CYCLE_OK;
}

SelectionCycleResult selection_cycle_age(SelectionCycleQueue *queue) {
  size_t player;
  if (queue == NULL) return SELECTION_CYCLE_ERROR_NULL_ARGUMENT;

  for (player = 0; player < PLAYER_MANAGER_CAPACITY; ++player) {
    if (queue->ttl[player] == 0) continue;
    --queue->ttl[player];
    if (queue->ttl[player] == 0) {
      queue->steps[player][SELECTION_CYCLE_WEAPON] = 0;
      queue->steps[player][SELECTION_CYCLE_ITEM] = 0;
    }
  }
  return SELECTION_CYCLE_OK;
}

int selection_cycle_pending(const SelectionCycleQueue *queue, PlayerId player,
                            unsigned int channel) {
  if (queue == NULL || !player_valid(player) || !channel_valid(channel))
    return 0;
  return queue->steps[(size_t)player][channel];
}

int selection_cycle_take(SelectionCycleQueue *queue, PlayerId player,
                         unsigned int channel) {
  int8_t *pending;
  int result;
  if (queue == NULL || !player_valid(player) || !channel_valid(channel))
    return 0;

  pending = &queue->steps[(size_t)player][channel];
  if (*pending == 0) return 0;
  result = *pending > 0 ? 1 : -1;
  *pending = (int8_t)(*pending - result);
  return result;
}

void selection_cycle_save(
    const SelectionCycleQueue *queue,
    int8_t out_steps[PLAYER_MANAGER_CAPACITY][SELECTION_CYCLE_CHANNEL_COUNT]) {
  if (queue == NULL || out_steps == NULL) return;
  memcpy(out_steps, queue->steps, sizeof queue->steps);
}

SelectionCycleResult selection_cycle_restore(
    SelectionCycleQueue *queue,
    const int8_t steps[PLAYER_MANAGER_CAPACITY]
                      [SELECTION_CYCLE_CHANNEL_COUNT]) {
  size_t player, channel;
  if (queue == NULL || steps == NULL)
    return SELECTION_CYCLE_ERROR_NULL_ARGUMENT;

  for (player = 0; player < PLAYER_MANAGER_CAPACITY; ++player) {
    for (channel = 0; channel < SELECTION_CYCLE_CHANNEL_COUNT; ++channel) {
      if (steps[player][channel] < -SELECTION_CYCLE_MAX_PENDING ||
          steps[player][channel] > SELECTION_CYCLE_MAX_PENDING)
        return SELECTION_CYCLE_ERROR_INVALID_DIRECTION;
    }
  }

  memcpy(queue->steps, steps, sizeof queue->steps);
  for (player = 0; player < PLAYER_MANAGER_CAPACITY; ++player) {
    if (queue->steps[player][SELECTION_CYCLE_WEAPON] != 0 ||
        queue->steps[player][SELECTION_CYCLE_ITEM] != 0)
      queue->ttl[player] = SELECTION_CYCLE_TTL_FRAMES;
    else
      queue->ttl[player] = 0;
  }
  return SELECTION_CYCLE_OK;
}
