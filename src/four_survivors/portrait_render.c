#include "portrait_render.h"

#include <stddef.h>

static bool portrait_destination_fits_legacy_map(uint16_t offset) {
  const uint32_t end = (uint32_t)offset +
      (uint32_t)(PORTRAIT_ROWS - 1) * PORTRAIT_MAP_ROW +
      PORTRAIT_ROW_BYTES;
  return end <= 0x0400u;
}

static bool portrait_map_regions_overlap(uint16_t a, uint16_t b) {
  for (uint32_t row_a = 0; row_a < PORTRAIT_ROWS; ++row_a) {
    const uint32_t start_a = (uint32_t)a + row_a * PORTRAIT_MAP_ROW;
    const uint32_t end_a = start_a + PORTRAIT_ROW_BYTES;
    for (uint32_t row_b = 0; row_b < PORTRAIT_ROWS; ++row_b) {
      const uint32_t start_b = (uint32_t)b + row_b * PORTRAIT_MAP_ROW;
      const uint32_t end_b = start_b + PORTRAIT_ROW_BYTES;
      if (start_a < end_b && start_b < end_a) return true;
    }
  }
  return false;
}

static bool portrait_destinations_overlap(
    const FourSurvivorsPortraitPlan *plan) {
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    if (!plan->portrait_visible[i]) continue;
    for (size_t j = i + 1u; j < PLAYER_MANAGER_CAPACITY; ++j) {
      if (!plan->portrait_visible[j]) continue;
      for (size_t row_i = 0; row_i < PORTRAIT_ROWS; ++row_i) {
        const uint32_t start_i =
            (uint32_t)PORTRAIT_MAP_AT + plan->tilemap_offset[i] +
            (uint32_t)row_i * PORTRAIT_MAP_ROW;
        const uint32_t end_i = start_i + PORTRAIT_ROW_BYTES;
        for (size_t row_j = 0; row_j < PORTRAIT_ROWS; ++row_j) {
          const uint32_t start_j =
              (uint32_t)PORTRAIT_MAP_AT + plan->tilemap_offset[j] +
              (uint32_t)row_j * PORTRAIT_MAP_ROW;
          const uint32_t end_j = start_j + PORTRAIT_ROW_BYTES;
          if (start_i < end_j && start_j < end_i) return true;
        }
      }
    }
  }
  return false;
}

static bool portrait_plan_valid(const FourSurvivorsPortraitPlan *plan) {
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    if ((plan->ready[i] && !plan->joined[i]) ||
        (plan->portrait_visible[i] && !plan->joined[i]))
      return false;
    if (plan->portrait_visible[i] &&
        (!portrait_copy_at_supported(plan->portrait_x[i],
                                     plan->tilemap_offset[i]) ||
         !portrait_destination_fits_legacy_map(plan->tilemap_offset[i])))
      return false;
  }
  return !portrait_destinations_overlap(plan);
}

FourSurvivorsPortraitRenderResult four_survivors_portrait_render_apply(
    Wram *w, const Rom *rom, PortCpu *cpu, uint16_t page, uint8_t db,
    const FourSurvivorsPortraitPlan *plan, uint16_t frame_records[4]) {
  if (w == NULL || rom == NULL || cpu == NULL || plan == NULL ||
      frame_records == NULL)
    return FOUR_SURVIVORS_PORTRAIT_RENDER_ERROR_NULL_ARGUMENT;

  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    if (frame_records[i] != 0u)
      return FOUR_SURVIVORS_PORTRAIT_RENDER_ERROR_OUTPUT_NOT_EMPTY;
  }
  if (!portrait_plan_valid(plan))
    return FOUR_SURVIVORS_PORTRAIT_RENDER_ERROR_INVALID_PLAN;

  const PortraitSpritePosition positions[PLAYER_MANAGER_CAPACITY] = {
      {plan->frame_position[0].x, plan->frame_position[0].y},
      {plan->frame_position[1].x, plan->frame_position[1].y},
      {plan->frame_position[2].x, plan->frame_position[2].y},
      {plan->frame_position[3].x, plan->frame_position[3].y}};
  const PortraitSpritesFourResult begun =
      portrait_sprites_begin_four(w, cpu, positions, frame_records);
  if (begun != PORTRAIT_SPRITES_FOUR_OK)
    return FOUR_SURVIVORS_PORTRAIT_RENDER_ERROR_FRAME_ALLOCATION;

  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    if (!plan->portrait_visible[i]) continue;
    PortraitCopyRegs copied = {0};
    if (!portrait_copy_at(w, rom, page, db, plan->portrait_x[i],
                          plan->tilemap_offset[i], &copied)) {
      const PortraitSpritesFourResult ended =
          portrait_sprites_end_four(w, frame_records);
      if (ended != PORTRAIT_SPRITES_FOUR_OK)
        return FOUR_SURVIVORS_PORTRAIT_RENDER_ERROR_FRAME_TEARDOWN;
      for (size_t j = 0; j < PLAYER_MANAGER_CAPACITY; ++j)
        frame_records[j] = 0;
      return FOUR_SURVIVORS_PORTRAIT_RENDER_ERROR_COPY;
    }
  }
  return FOUR_SURVIVORS_PORTRAIT_RENDER_OK;
}
