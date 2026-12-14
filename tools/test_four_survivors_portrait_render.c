#include "portrait_render.h"

#include "port/thread.h"
#include "port/oam.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

#define ROM_SIZE 0x20000u
#define ROM_PORTRAIT_TABLE 0x1aa4u
#define ROM_PORTRAIT_0 0x10000u
#define ROM_PORTRAIT_2 0x10100u

static void write_pointer(uint8_t *rom, size_t table_offset,
                          uint16_t source_address, uint16_t source_bank) {
  rom[table_offset] = (uint8_t)source_address;
  rom[table_offset + 1u] = (uint8_t)(source_address >> 8);
  rom[table_offset + 2u] = (uint8_t)source_bank;
  rom[table_offset + 3u] = (uint8_t)(source_bank >> 8);
}

static void setup_thread(Wram *wram, PortCpu *cpu) {
  memset(wram, 0, sizeof *wram);
  memset(cpu, 0, sizeof *cpu);
  wram_w16(wram, W_SCHED_CUR_TASK, 0);
  wram_w16(wram, W_THREAD_WAIT, THREAD_WAIT_NEW);
  cpu->db = 0x80;
  cpu->d = 0x0100;
}

static void test_lobby_plan_renders_original_portraits_for_four_slots(void) {
  Wram wram;
  PortCpu cpu;
  uint16_t records[4] = {0};
  uint8_t rom_bytes[ROM_SIZE] = {0};
  Rom rom = {rom_bytes, sizeof rom_bytes};
  FourSurvivorsLobby lobby;
  FourSurvivorsPortraitPlan plan;

  assert(four_survivors_lobby_init(&lobby, true) == FOUR_SURVIVORS_LOBBY_OK);
  for (unsigned i = 0; i < 3u; ++i)
    assert(four_survivors_lobby_join(&lobby, (PlayerId)i) ==
           FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_select_character(&lobby, PLAYER_ID_P1, 0u) ==
         FOUR_SURVIVORS_LOBBY_OK);
  assert(four_survivors_lobby_select_character(&lobby, PLAYER_ID_P2, 2u) ==
         FOUR_SURVIVORS_LOBBY_OK);
  const uint16_t offsets[4] = {0x0000, 0x001a, 0x0400, 0x0600};
  const FourSurvivorsPortraitFramePosition positions[4] = {
      {24, 40}, {120, 40}, {24, 144}, {120, 144}};
  assert(four_survivors_portrait_plan_build(&lobby, offsets, positions,
                                             &plan) ==
         FOUR_SURVIVORS_PORTRAIT_PLAN_OK);

  write_pointer(rom_bytes, ROM_PORTRAIT_TABLE, 0x8000, 0x0082);
  write_pointer(rom_bytes, ROM_PORTRAIT_TABLE + 4u, 0x8100, 0x0082);
  memset(rom_bytes + ROM_PORTRAIT_0, 0x11,
         PORTRAIT_ROWS * PORTRAIT_ROW_BYTES);
  memset(rom_bytes + ROM_PORTRAIT_2, 0x22,
         PORTRAIT_ROWS * PORTRAIT_ROW_BYTES);
  setup_thread(&wram, &cpu);
  wram_w8(&wram, PORTRAIT_MAP_AT + offsets[3], 0xcc);

  assert(four_survivors_portrait_render_apply(
             &wram, &rom, &cpu, 0x3000, 0x80, &plan, records) ==
         FOUR_SURVIVORS_PORTRAIT_RENDER_OK);

  const uint16_t map0 = (uint16_t)(PORTRAIT_MAP_AT + offsets[0]);
  const uint16_t map1 = (uint16_t)(PORTRAIT_MAP_AT + offsets[1]);
  const uint16_t map2 = (uint16_t)(PORTRAIT_MAP_AT + offsets[2]);
  const uint16_t map3 = (uint16_t)(PORTRAIT_MAP_AT + offsets[3]);
  assert(wram_r8(&wram, map0) == 0x11);
  assert(wram_r8(&wram, map1) == 0x22);
  assert(wram_r8(&wram, map2) == 0);
  assert(wram_r8(&wram, map3) == 0xcc);
  for (size_t i = 0; i < 4; ++i) {
    assert((wram_r16(&wram, records[i] + ACTOR_FLAGS) & ACTOR_ACTIVE) != 0);
    assert(wram_r16(&wram, records[i] + ACTOR_X) == positions[i].x);
    assert(wram_r16(&wram, records[i] + ACTOR_Y) == positions[i].y);
  }
  assert(portrait_sprites_end_four(&wram, records) == PORTRAIT_SPRITES_FOUR_OK);
}


static void test_third_visible_portrait_exceeds_legacy_copy_region(void) {
  Wram wram;
  PortCpu cpu;
  uint16_t records[4] = {0};
  uint8_t rom_bytes[ROM_SIZE] = {0};
  Rom rom = {rom_bytes, sizeof rom_bytes};
  FourSurvivorsPortraitPlan plan = {0};
  setup_thread(&wram, &cpu);
  for (size_t i = 0; i < 3u; ++i) {
    plan.joined[i] = true;
    plan.portrait_visible[i] = true;
    plan.portrait_x[i] = (i & 1u) ? 4u : 0u;
  }
  plan.tilemap_offset[0] = 0x0000u;
  plan.tilemap_offset[1] = 0x001au;
  plan.tilemap_offset[2] = 0x0400u;
  assert(four_survivors_portrait_render_apply(
             &wram, &rom, &cpu, 0x3000, 0x80, &plan, records) ==
         FOUR_SURVIVORS_PORTRAIT_RENDER_ERROR_INVALID_PLAN);
  assert(wram_r16(&wram, W_ACTOR_LIST_HEAD) == 0u);
  for (size_t i = 0; i < 4u; ++i) assert(records[i] == 0u);
}

static void test_invalid_plan_fails_before_allocating_frames(void) {
  Wram wram;
  PortCpu cpu;
  uint16_t records[4] = {0};
  uint8_t rom_bytes[ROM_SIZE] = {0};
  Rom rom = {rom_bytes, sizeof rom_bytes};
  FourSurvivorsPortraitPlan plan = {0};
  setup_thread(&wram, &cpu);
  plan.portrait_visible[2] = true;
  plan.portrait_x[2] = 2u;
  plan.tilemap_offset[2] = 0x0200u;

  assert(four_survivors_portrait_render_apply(
             &wram, &rom, &cpu, 0x3000, 0x80, &plan, records) ==
         FOUR_SURVIVORS_PORTRAIT_RENDER_ERROR_INVALID_PLAN);
  assert(wram_r16(&wram, W_ACTOR_LIST_HEAD) == 0u);
  for (size_t i = 0; i < 4; ++i) assert(records[i] == 0);
}


static void test_third_visible_portrait_exceeds_legacy_dma_capacity(void) {
  Wram wram;
  PortCpu cpu;
  uint16_t records[4] = {0};
  uint8_t rom_bytes[ROM_SIZE] = {0};
  Rom rom = {rom_bytes, sizeof rom_bytes};
  FourSurvivorsPortraitPlan plan = {0};
  setup_thread(&wram, &cpu);
  for (size_t i = 0; i < 3u; ++i) {
    plan.joined[i] = true;
    plan.portrait_visible[i] = true;
    plan.portrait_x[i] = (i & 1u) ? 4u : 0u;
  }
  plan.tilemap_offset[0] = 0x0000u;
  plan.tilemap_offset[1] = 0x001au;
  plan.tilemap_offset[2] = 0x0400u;
  assert(four_survivors_portrait_render_apply(
             &wram, &rom, &cpu, 0x3000, 0x80, &plan, records) ==
         FOUR_SURVIVORS_PORTRAIT_RENDER_ERROR_INVALID_PLAN);
  assert(wram_r16(&wram, W_ACTOR_LIST_HEAD) == 0u);
  for (size_t i = 0; i < 4u; ++i) assert(records[i] == 0u);
}

static void test_overlapping_portrait_destinations_fail_before_allocation(void) {
  Wram wram;
  PortCpu cpu;
  uint16_t records[4] = {0};
  uint8_t rom_bytes[ROM_SIZE] = {0};
  Rom rom = {rom_bytes, sizeof rom_bytes};
  FourSurvivorsPortraitPlan plan = {0};
  setup_thread(&wram, &cpu);
  plan.joined[0] = true;
  plan.joined[1] = true;
  plan.portrait_visible[0] = true;
  plan.portrait_visible[1] = true;
  plan.portrait_x[0] = 0u;
  plan.portrait_x[1] = 4u;
  plan.tilemap_offset[0] = 0x0000u;
  plan.tilemap_offset[1] = 0x0010u;
  assert(four_survivors_portrait_render_apply(
             &wram, &rom, &cpu, 0x3000, 0x80, &plan, records) ==
         FOUR_SURVIVORS_PORTRAIT_RENDER_ERROR_INVALID_PLAN);
  assert(wram_r16(&wram, W_ACTOR_LIST_HEAD) == 0u);
  for (size_t i = 0; i < 4; ++i) assert(records[i] == 0u);
}

static void test_invalid_slot_visibility_and_readiness_fail_closed(void) {
  Wram wram;
  PortCpu cpu;
  uint16_t records[4] = {0};
  uint8_t rom_bytes[ROM_SIZE] = {0};
  Rom rom = {rom_bytes, sizeof rom_bytes};
  FourSurvivorsPortraitPlan plan = {0};
  setup_thread(&wram, &cpu);
  plan.portrait_visible[2] = true;
  plan.portrait_x[2] = 0u;
  plan.tilemap_offset[2] = 0x0200u;
  assert(four_survivors_portrait_render_apply(
             &wram, &rom, &cpu, 0x3000, 0x80, &plan, records) ==
         FOUR_SURVIVORS_PORTRAIT_RENDER_ERROR_INVALID_PLAN);
  plan.portrait_visible[2] = false;
  plan.ready[2] = true;
  assert(four_survivors_portrait_render_apply(
             &wram, &rom, &cpu, 0x3000, 0x80, &plan, records) ==
         FOUR_SURVIVORS_PORTRAIT_RENDER_ERROR_INVALID_PLAN);
  assert(wram_r16(&wram, W_ACTOR_LIST_HEAD) == 0u);
  for (size_t i = 0; i < 4; ++i) assert(records[i] == 0u);
}

static void test_nonempty_output_handles_are_not_overwritten(void) {
  Wram wram;
  PortCpu cpu;
  uint16_t records[4] = {0x1234u, 0u, 0u, 0u};
  uint8_t rom_bytes[ROM_SIZE] = {0};
  Rom rom = {rom_bytes, sizeof rom_bytes};
  FourSurvivorsPortraitPlan plan = {0};
  setup_thread(&wram, &cpu);
  assert(four_survivors_portrait_render_apply(
             &wram, &rom, &cpu, 0x3000, 0x80, &plan, records) ==
         FOUR_SURVIVORS_PORTRAIT_RENDER_ERROR_OUTPUT_NOT_EMPTY);
  assert(records[0] == 0x1234u);
  assert(wram_r16(&wram, W_ACTOR_LIST_HEAD) == 0u);
}


static void test_overlapping_and_wrapping_destinations_are_rejected(void) {
  Wram wram;
  PortCpu cpu;
  uint16_t records[4] = {0};
  uint8_t rom_bytes[ROM_SIZE] = {0};
  Rom rom = {rom_bytes, sizeof rom_bytes};
  FourSurvivorsPortraitPlan plan = {0};
  setup_thread(&wram, &cpu);
  plan.joined[0] = true;
  plan.joined[1] = true;
  plan.portrait_visible[0] = true;
  plan.portrait_visible[1] = true;
  plan.portrait_x[0] = 0u;
  plan.portrait_x[1] = 4u;
  plan.tilemap_offset[0] = 0x0000u;
  plan.tilemap_offset[1] = 0x0010u; /* overlaps row 0 of slot 0 */
  plan.tilemap_offset[2] = 0x0600u;
  plan.tilemap_offset[3] = 0x0800u;
  assert(four_survivors_portrait_render_apply(
             &wram, &rom, &cpu, 0x3000, 0x80, &plan, records) ==
         FOUR_SURVIVORS_PORTRAIT_RENDER_ERROR_INVALID_PLAN);
  plan.tilemap_offset[1] = 0x001au;
  plan.tilemap_offset[0] = 0x9726u; /* full image exceeds legacy map */
  assert(four_survivors_portrait_render_apply(
             &wram, &rom, &cpu, 0x3000, 0x80, &plan, records) ==
         FOUR_SURVIVORS_PORTRAIT_RENDER_ERROR_INVALID_PLAN);
  assert(wram_r16(&wram, W_ACTOR_LIST_HEAD) == 0u);
  for (size_t i = 0; i < 4; ++i) assert(records[i] == 0u);
}

static void test_null_inputs_fail_closed(void) {
  Wram wram;
  PortCpu cpu;
  uint16_t records[4] = {0};
  FourSurvivorsPortraitPlan plan = {0};
  setup_thread(&wram, &cpu);
  assert(four_survivors_portrait_render_apply(
             &wram, NULL, &cpu, 0x3000, 0x80, &plan, records) ==
         FOUR_SURVIVORS_PORTRAIT_RENDER_ERROR_NULL_ARGUMENT);
  assert(wram_r16(&wram, W_ACTOR_LIST_HEAD) == 0u);
}

int main(void) {
  test_lobby_plan_renders_original_portraits_for_four_slots();
  test_invalid_plan_fails_before_allocating_frames();
  test_third_visible_portrait_exceeds_legacy_dma_capacity();
  test_overlapping_portrait_destinations_fail_before_allocation();
  test_invalid_slot_visibility_and_readiness_fail_closed();
  test_nonempty_output_handles_are_not_overwritten();
  test_overlapping_and_wrapping_destinations_are_rejected();
  test_null_inputs_fail_closed();
  puts("Four Survivors portrait render integration: 7/7 tests passed");
  return 0;
}
