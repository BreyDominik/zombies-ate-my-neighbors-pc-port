#ifndef ZAMN_FOUR_SURVIVORS_INPUT_FRAME_H
#define ZAMN_FOUR_SURVIVORS_INPUT_FRAME_H
#include "player_manager.h"
#include <stdbool.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Backend-neutral sample. Action bits are opaque; axis values use int16_t range. */
typedef struct {
  bool valid;
  uint32_t actions;
  int16_t move_x, move_y, aim_x, aim_y;
} PlayerInputSample;
typedef struct { PlayerInputSample players[PLAYER_MANAGER_CAPACITY]; } InputFrame;
typedef enum {
  INPUT_FRAME_OK = 0,
  INPUT_FRAME_ERROR_NULL_ARGUMENT,
  INPUT_FRAME_ERROR_INVALID_ID,
  INPUT_FRAME_ERROR_SAMPLE_INVALID
} InputFrameResult;
InputFrameResult input_frame_begin(InputFrame *frame);
InputFrameResult input_frame_set(InputFrame *frame, PlayerId id,
                                 const PlayerInputSample *sample);
const PlayerInputSample *input_frame_get(const InputFrame *frame, PlayerId id);
InputFrameResult input_frame_clear_player(InputFrame *frame, PlayerId id);
#ifdef __cplusplus
}
#endif
#endif
