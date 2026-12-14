#include "input_frame.h"
#include <stddef.h>
static bool valid_id(PlayerId id) {
  return (unsigned int)id < PLAYER_MANAGER_CAPACITY;
}
InputFrameResult input_frame_begin(InputFrame *frame) {
  size_t i;
  if (frame == NULL) return INPUT_FRAME_ERROR_NULL_ARGUMENT;
  for (i = 0; i < PLAYER_MANAGER_CAPACITY; ++i)
    frame->players[i] = (PlayerInputSample){0};
  return INPUT_FRAME_OK;
}
InputFrameResult input_frame_set(InputFrame *frame, PlayerId id,
                                 const PlayerInputSample *sample) {
  if (frame == NULL || sample == NULL) return INPUT_FRAME_ERROR_NULL_ARGUMENT;
  if (!valid_id(id)) return INPUT_FRAME_ERROR_INVALID_ID;
  if (!sample->valid) return INPUT_FRAME_ERROR_SAMPLE_INVALID;
  frame->players[(size_t)id] = *sample;
  return INPUT_FRAME_OK;
}
const PlayerInputSample *input_frame_get(const InputFrame *frame, PlayerId id) {
  const PlayerInputSample *sample;
  if (frame == NULL || !valid_id(id)) return NULL;
  sample = &frame->players[(size_t)id];
  return sample->valid ? sample : NULL;
}
InputFrameResult input_frame_clear_player(InputFrame *frame, PlayerId id) {
  if (frame == NULL) return INPUT_FRAME_ERROR_NULL_ARGUMENT;
  if (!valid_id(id)) return INPUT_FRAME_ERROR_INVALID_ID;
  frame->players[(size_t)id] = (PlayerInputSample){0};
  return INPUT_FRAME_OK;
}
