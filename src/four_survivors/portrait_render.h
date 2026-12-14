#ifndef ZAMN_FOUR_SURVIVORS_PORTRAIT_RENDER_H
#define ZAMN_FOUR_SURVIVORS_PORTRAIT_RENDER_H

#include "portrait_plan.h"
#include "port/frontend.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
  FOUR_SURVIVORS_PORTRAIT_RENDER_OK = 0,
  FOUR_SURVIVORS_PORTRAIT_RENDER_ERROR_NULL_ARGUMENT,
  FOUR_SURVIVORS_PORTRAIT_RENDER_ERROR_INVALID_PLAN,
  FOUR_SURVIVORS_PORTRAIT_RENDER_ERROR_OUTPUT_NOT_EMPTY,
  FOUR_SURVIVORS_PORTRAIT_RENDER_ERROR_FRAME_ALLOCATION,
  FOUR_SURVIVORS_PORTRAIT_RENDER_ERROR_COPY,
  FOUR_SURVIVORS_PORTRAIT_RENDER_ERROR_FRAME_TEARDOWN
} FourSurvivorsPortraitRenderResult;

/*
 * Execute a caller-built lobby portrait plan using original portrait art and
 * four original frame sprites. The caller owns layout offsets/positions and
 * retains the returned actor handles for later teardown. frame_records must
 * contain four zero handles; nonzero entries are never overwritten.
 */
FourSurvivorsPortraitRenderResult four_survivors_portrait_render_apply(
    Wram *w, const Rom *rom, PortCpu *cpu, uint16_t page, uint8_t db,
    const FourSurvivorsPortraitPlan *plan, uint16_t frame_records[4]);

#ifdef __cplusplus
}
#endif

#endif
