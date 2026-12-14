#include "input_manager.h"

#include <stddef.h>

static bool input_manager_id_valid(PlayerId player) {
  return (unsigned int)player < PLAYER_MANAGER_CAPACITY;
}

static bool input_manager_has_source(const InputPlayerBinding *binding) {
  return binding->gamepad_assigned || binding->keyboard_enabled;
}

void input_manager_init(InputManager *manager) {
  size_t i;
  if (manager == NULL) return;
  for (i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    manager->players[i].gamepad_assigned = false;
    manager->players[i].gamepad_instance_id = 0;
    manager->players[i].keyboard_enabled = false;
  }
  (void)input_frame_begin(&manager->frame);
}

InputManagerResult input_manager_begin_frame(InputManager *manager) {
  if (manager == NULL) return INPUT_MANAGER_ERROR_NULL_ARGUMENT;
  return input_frame_begin(&manager->frame) == INPUT_FRAME_OK
             ? INPUT_MANAGER_OK
             : INPUT_MANAGER_ERROR_NULL_ARGUMENT;
}

InputManagerResult input_manager_assign_gamepad(InputManager *manager,
                                                PlayerId player,
                                                int32_t instance_id) {
  size_t i;
  InputPlayerBinding *target;
  if (manager == NULL) return INPUT_MANAGER_ERROR_NULL_ARGUMENT;
  if (!input_manager_id_valid(player)) return INPUT_MANAGER_ERROR_INVALID_ID;
  if (instance_id < 0) return INPUT_MANAGER_ERROR_INVALID_DEVICE_ID;
  target = &manager->players[(size_t)player];

  for (i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    const InputPlayerBinding *binding = &manager->players[i];
    if (binding->gamepad_assigned && binding->gamepad_instance_id == instance_id) {
      return i == (size_t)player ? INPUT_MANAGER_OK
                                 : INPUT_MANAGER_ERROR_DEVICE_ALREADY_ASSIGNED;
    }
  }
  if (target->gamepad_assigned) return INPUT_MANAGER_ERROR_PLAYER_HAS_GAMEPAD;

  target->gamepad_assigned = true;
  target->gamepad_instance_id = instance_id;
  (void)input_frame_clear_player(&manager->frame, player);
  return INPUT_MANAGER_OK;
}

InputManagerResult input_manager_unassign_gamepad(InputManager *manager,
                                                  PlayerId player) {
  InputPlayerBinding *binding;
  if (manager == NULL) return INPUT_MANAGER_ERROR_NULL_ARGUMENT;
  if (!input_manager_id_valid(player)) return INPUT_MANAGER_ERROR_INVALID_ID;
  binding = &manager->players[(size_t)player];
  if (!binding->gamepad_assigned) return INPUT_MANAGER_ERROR_DEVICE_NOT_ASSIGNED;

  binding->gamepad_assigned = false;
  binding->gamepad_instance_id = 0;
  (void)input_frame_clear_player(&manager->frame, player);
  return INPUT_MANAGER_OK;
}

InputManagerResult input_manager_disconnect_gamepad(InputManager *manager,
                                                    int32_t instance_id) {
  size_t i;
  if (manager == NULL) return INPUT_MANAGER_ERROR_NULL_ARGUMENT;
  for (i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    InputPlayerBinding *binding = &manager->players[i];
    if (binding->gamepad_assigned && binding->gamepad_instance_id == instance_id) {
      binding->gamepad_assigned = false;
      binding->gamepad_instance_id = 0;
      (void)input_frame_clear_player(&manager->frame, (PlayerId)i);
      return INPUT_MANAGER_OK;
    }
  }
  return INPUT_MANAGER_ERROR_DEVICE_NOT_ASSIGNED;
}

InputManagerResult input_manager_set_keyboard_enabled(InputManager *manager,
                                                      PlayerId player,
                                                      bool enabled) {
  InputPlayerBinding *binding;
  if (manager == NULL) return INPUT_MANAGER_ERROR_NULL_ARGUMENT;
  if (!input_manager_id_valid(player)) return INPUT_MANAGER_ERROR_INVALID_ID;
  binding = &manager->players[(size_t)player];
  if (binding->keyboard_enabled != enabled) {
    binding->keyboard_enabled = enabled;
    (void)input_frame_clear_player(&manager->frame, player);
  }
  return INPUT_MANAGER_OK;
}

const InputPlayerBinding *input_manager_get_binding(const InputManager *manager,
                                                    PlayerId player) {
  if (manager == NULL || !input_manager_id_valid(player)) return NULL;
  return &manager->players[(size_t)player];
}

InputManagerResult input_manager_publish_sample(InputManager *manager,
                                                PlayerId player,
                                                const PlayerInputSample *sample) {
  const InputPlayerBinding *binding;
  InputFrameResult result;
  if (manager == NULL || sample == NULL) return INPUT_MANAGER_ERROR_NULL_ARGUMENT;
  if (!input_manager_id_valid(player)) return INPUT_MANAGER_ERROR_INVALID_ID;
  binding = &manager->players[(size_t)player];
  if (!input_manager_has_source(binding)) return INPUT_MANAGER_ERROR_NO_INPUT_SOURCE;
  result = input_frame_set(&manager->frame, player, sample);
  if (result == INPUT_FRAME_ERROR_SAMPLE_INVALID) {
    return INPUT_MANAGER_ERROR_INVALID_SAMPLE;
  }
  return result == INPUT_FRAME_OK ? INPUT_MANAGER_OK
                                  : INPUT_MANAGER_ERROR_NULL_ARGUMENT;
}

const PlayerInputSample *input_manager_get_sample(const InputManager *manager,
                                                  PlayerId player) {
  if (manager == NULL) return NULL;
  return input_frame_get(&manager->frame, player);
}
