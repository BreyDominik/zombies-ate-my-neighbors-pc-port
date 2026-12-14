#ifndef ZAMN_FOUR_SURVIVORS_INPUT_MANAGER_H
#define ZAMN_FOUR_SURVIVORS_INPUT_MANAGER_H

#include "input_frame.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  bool gamepad_assigned;
  int32_t gamepad_instance_id;
  bool keyboard_enabled;
} InputPlayerBinding;

typedef struct {
  InputPlayerBinding players[PLAYER_MANAGER_CAPACITY];
  InputFrame frame;
} InputManager;

typedef enum {
  INPUT_MANAGER_OK = 0,
  INPUT_MANAGER_ERROR_NULL_ARGUMENT,
  INPUT_MANAGER_ERROR_INVALID_ID,
  INPUT_MANAGER_ERROR_INVALID_DEVICE_ID,
  INPUT_MANAGER_ERROR_DEVICE_ALREADY_ASSIGNED,
  INPUT_MANAGER_ERROR_PLAYER_HAS_GAMEPAD,
  INPUT_MANAGER_ERROR_DEVICE_NOT_ASSIGNED,
  INPUT_MANAGER_ERROR_NO_INPUT_SOURCE,
  INPUT_MANAGER_ERROR_INVALID_SAMPLE
} InputManagerResult;

/* Device IDs are backend instance IDs, not device-list indices or PlayerIds. */
void input_manager_init(InputManager *manager);
InputManagerResult input_manager_begin_frame(InputManager *manager);
InputManagerResult input_manager_assign_gamepad(InputManager *manager,
                                                PlayerId player,
                                                int32_t instance_id);
InputManagerResult input_manager_unassign_gamepad(InputManager *manager,
                                                  PlayerId player);
InputManagerResult input_manager_disconnect_gamepad(InputManager *manager,
                                                    int32_t instance_id);
InputManagerResult input_manager_set_keyboard_enabled(InputManager *manager,
                                                      PlayerId player,
                                                      bool enabled);
const InputPlayerBinding *input_manager_get_binding(const InputManager *manager,
                                                    PlayerId player);

/* Publish one normalized, combined sample per player and frame. */
InputManagerResult input_manager_publish_sample(InputManager *manager,
                                                PlayerId player,
                                                const PlayerInputSample *sample);
const PlayerInputSample *input_manager_get_sample(const InputManager *manager,
                                                  PlayerId player);

#ifdef __cplusplus
}
#endif

#endif
