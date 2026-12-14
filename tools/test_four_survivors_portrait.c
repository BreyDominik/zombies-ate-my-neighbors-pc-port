#include "port/frontend.h"
#include "port/oam.h"
#include "port/thread.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_portrait_copy_at_uses_original_art_and_custom_destination(void) {
  uint8_t rom_bytes[0x20000] = {0};
  Rom rom = {rom_bytes, sizeof rom_bytes};
  Wram wram;
  memset(&wram, 0xcc, sizeof wram);

  /* DB=$80, PORTRAIT_PICTURES[0] -> $82:$8000. */
  rom_bytes[0x1aa4] = 0x00;
  rom_bytes[0x1aa5] = 0x80;
  rom_bytes[0x1aa6] = 0x82;
  rom_bytes[0x1aa7] = 0x00;
  for (size_t i = 0; i < PORTRAIT_ROWS * PORTRAIT_ROW_BYTES; ++i)
    rom_bytes[0x10000 + i] = (uint8_t)(i * 7u + 3u);

  const uint16_t page = 0x3000;
  const uint16_t offset = 0x001a;
  const uint16_t destination = (uint16_t)(PORTRAIT_MAP_AT + offset);
  PortraitCopyRegs out = {0};

  assert(portrait_copy_at_supported(0, offset));
  assert(portrait_copy_at_supported(4, offset));
  assert(portrait_copy_at(&wram, &rom, page, 0x80, 0, offset, &out));
  for (size_t row = 0; row < PORTRAIT_ROWS; ++row) {
    for (size_t byte = 0; byte < PORTRAIT_ROW_BYTES; ++byte) {
      const size_t source = row * PORTRAIT_ROW_BYTES + byte;
      const size_t target = destination + row * PORTRAIT_MAP_ROW + byte;
      assert(wram_r8(&wram, (uint32_t)target) == rom_bytes[0x10000 + source]);
    }
    const size_t padding = destination + row * PORTRAIT_MAP_ROW +
                           PORTRAIT_ROW_BYTES;
    if (row + 1u < PORTRAIT_ROWS)
      assert(wram_r8(&wram, (uint32_t)padding) == 0xcc);
  }
  assert(out.a == destination + PORTRAIT_ROWS * PORTRAIT_MAP_ROW);
}

static void test_portrait_copy_at_rejects_invalid_request_without_mutation(void) {
  uint8_t rom_bytes[0x20000] = {0};
  Rom rom = {rom_bytes, sizeof rom_bytes};
  Wram wram;
  Wram before;
  memset(&wram, 0x5a, sizeof wram);
  before = wram;
  PortraitCopyRegs out = {0};

  assert(!portrait_copy_at_supported(2, 0x0200));
  assert(!portrait_copy_at_supported(0, 0x0201));
  assert(!portrait_copy_at_supported(0, 0x0400));
  assert(!portrait_copy_at_supported(0, 0x9724));
  assert(!portrait_copy_at(&wram, &rom, 0x3000, 0x80, 2, 0x0200, &out));
  assert(!portrait_copy_at(&wram, &rom, 0x3000, 0x80, 0, 0x0201, &out));
  assert(!portrait_copy_at(&wram, &rom, 0x3000, 0x80, 0, 0x9724, &out));
  assert(memcmp(&wram, &before, sizeof wram) == 0);
  assert(!portrait_copy_at(NULL, &rom, 0x3000, 0x80, 0, 0x0200, &out));
}

static void setup_live_thread(Wram *wram, PortCpu *cpu) {
  memset(wram, 0, sizeof *wram);
  memset(cpu, 0, sizeof *cpu);
  wram_w16(wram, W_SCHED_CUR_TASK, 0);
  wram_w16(wram, W_THREAD_WAIT, THREAD_WAIT_NEW);
  cpu->db = 0x80;
  cpu->d = 0x0100;
}

static void test_four_portrait_sprites_allocate_and_use_caller_positions(void) {
  Wram wram;
  PortCpu cpu;
  uint16_t records[4] = {0};
  const PortraitSpritePosition positions[4] = {
      {24, 40}, {120, 40}, {24, 144}, {120, 144}};
  setup_live_thread(&wram, &cpu);

  assert(portrait_sprites_begin_four(&wram, &cpu, positions, records) ==
         PORTRAIT_SPRITES_FOUR_OK);
  for (size_t i = 0; i < 4; ++i) {
    const uint16_t record = records[i];
    assert(record >= W_ACTOR_SLOTS && record <= ACTOR_SLOT_LAST);
    for (size_t j = 0; j < i; ++j) assert(records[j] != record);
    assert((wram_r16(&wram, record + ACTOR_FLAGS) &
            (ACTOR_ACTIVE | PORTRAIT_SPRITE_FLAGS)) ==
           (ACTOR_ACTIVE | PORTRAIT_SPRITE_FLAGS));
    assert(wram_r16(&wram, record + ACTOR_X) == positions[i].x);
    assert(wram_r16(&wram, record + ACTOR_Y) == positions[i].y);
    assert(wram_r16(&wram, record + ACTOR_META_BANK) ==
           FRONTEND_PICTURE_BANK);
    assert(wram_r16(&wram, record + ACTOR_META) == PORTRAIT_SPRITE_PICTURE);
    assert(wram_r16(&wram, record + ACTOR_THREAD) == 0);
    assert(wram_r16(&wram, record + ACTOR_COLLIDE_ID) == 0);
    assert(actor_list_place(&wram, record) >= 0);
  }
  assert(wram_r16(&wram, W_THREAD_HANDLER) == 0);
  assert(wram_r16(&wram, W_THREAD_HANDLER_BANK) == 0);
}

static void test_four_portrait_sprite_allocation_rolls_back_on_shortage(void) {
  Wram wram;
  PortCpu cpu;
  uint16_t records[4] = {0xaaaa, 0xbbbb, 0xcccc, 0xdddd};
  const PortraitSpritePosition positions[4] = {
      {24, 40}, {120, 40}, {24, 144}, {120, 144}};
  setup_live_thread(&wram, &cpu);

  uint16_t head = 0;
  for (int i = 0; i < ACTOR_SLOT_COUNT - 3; ++i) {
    const uint16_t record =
        (uint16_t)(W_ACTOR_SLOTS + i * ACTOR_SLOT_STRIDE);
    wram_w16(&wram, record + ACTOR_FLAGS, ACTOR_ACTIVE);
    wram_w16(&wram, record + ACTOR_THREAD, 0);
    wram_w16(&wram, record + ACTOR_NEXT, head);
    head = record;
  }
  wram_w16(&wram, W_ACTOR_LIST_HEAD, head);

  assert(portrait_sprites_begin_four(&wram, &cpu, positions, records) ==
         PORTRAIT_SPRITES_FOUR_ERROR_NO_RECORDS);
  assert(wram_r16(&wram, W_ACTOR_LIST_HEAD) == head);
  for (size_t i = 0; i < 4; ++i) assert(records[i] == 0);
  for (int i = ACTOR_SLOT_COUNT - 3; i < ACTOR_SLOT_COUNT; ++i) {
    const uint16_t record =
        (uint16_t)(W_ACTOR_SLOTS + i * ACTOR_SLOT_STRIDE);
    assert((wram_r16(&wram, record + ACTOR_FLAGS) & ACTOR_ACTIVE) == 0);
  }
}

static void test_four_portrait_sprites_reject_invalid_thread_and_actor_list(void) {
  Wram wram;
  PortCpu cpu;
  uint16_t records[4] = {0};
  const PortraitSpritePosition positions[4] = {
      {24, 40}, {120, 40}, {24, 144}, {120, 144}};
  memset(&wram, 0, sizeof wram);
  memset(&cpu, 0, sizeof cpu);
  cpu.db = 0x80;
  assert(portrait_sprites_begin_four(&wram, &cpu, positions, records) ==
         PORTRAIT_SPRITES_FOUR_ERROR_INVALID_THREAD);

  setup_live_thread(&wram, &cpu);
  wram_w16(&wram, W_ACTOR_LIST_HEAD, 0x1234);
  assert(portrait_sprites_begin_four(&wram, &cpu, positions, records) ==
         PORTRAIT_SPRITES_FOUR_ERROR_CORRUPT_ACTOR_LIST);
  assert(wram_r16(&wram, W_ACTOR_LIST_HEAD) == 0x1234);
  for (size_t i = 0; i < 4; ++i) assert(records[i] == 0);
}


static void test_four_portrait_sprite_teardown_is_idempotent(void) {
  Wram wram;
  PortCpu cpu;
  uint16_t records[4] = {0};
  const PortraitSpritePosition positions[4] = {
      {24, 40}, {120, 40}, {24, 144}, {120, 144}};
  setup_live_thread(&wram, &cpu);
  assert(portrait_sprites_begin_four(&wram, &cpu, positions, records) ==
         PORTRAIT_SPRITES_FOUR_OK);
  assert(portrait_sprites_end_four(&wram, records) == PORTRAIT_SPRITES_FOUR_OK);
  assert(wram_r16(&wram, W_ACTOR_LIST_HEAD) == 0u);
  for (size_t i = 0; i < 4; ++i)
    assert((wram_r16(&wram, records[i] + ACTOR_FLAGS) & ACTOR_ACTIVE) == 0);
  assert(portrait_sprites_end_four(&wram, records) == PORTRAIT_SPRITES_FOUR_OK);
}

static void test_four_portrait_sprite_teardown_requires_original_owner(void) {
  Wram wram;
  PortCpu cpu;
  uint16_t records[4] = {0};
  const PortraitSpritePosition positions[4] = {
      {24, 40}, {120, 40}, {24, 144}, {120, 144}};
  setup_live_thread(&wram, &cpu);
  assert(portrait_sprites_begin_four(&wram, &cpu, positions, records) ==
         PORTRAIT_SPRITES_FOUR_OK);
  wram_w16(&wram, W_THREAD_WAIT + 2, THREAD_WAIT_NEW);
  wram_w16(&wram, W_SCHED_CUR_TASK, 2);
  assert(portrait_sprites_end_four(&wram, records) ==
         PORTRAIT_SPRITES_FOUR_ERROR_OWNER_MISMATCH);
  for (size_t i = 0; i < 4; ++i)
    assert((wram_r16(&wram, records[i] + ACTOR_FLAGS) & ACTOR_ACTIVE) != 0);
  wram_w16(&wram, W_SCHED_CUR_TASK, 0);
  assert(portrait_sprites_end_four(&wram, records) == PORTRAIT_SPRITES_FOUR_OK);
}

static void test_four_portrait_sprite_teardown_accepts_prior_partial_cleanup(void) {
  Wram wram;
  PortCpu cpu;
  uint16_t records[4] = {0};
  const PortraitSpritePosition positions[4] = {
      {24, 40}, {120, 40}, {24, 144}, {120, 144}};
  setup_live_thread(&wram, &cpu);
  assert(portrait_sprites_begin_four(&wram, &cpu, positions, records) ==
         PORTRAIT_SPRITES_FOUR_OK);
  SlotFreeRegs freed;
  actor_slot_free(&wram, records[0], 0, 0, 0, &freed);
  assert(portrait_sprites_end_four(&wram, records) == PORTRAIT_SPRITES_FOUR_OK);
  assert(wram_r16(&wram, W_ACTOR_LIST_HEAD) == 0u);
}

int main(void) {
  test_portrait_copy_at_uses_original_art_and_custom_destination();
  test_portrait_copy_at_rejects_invalid_request_without_mutation();
  test_four_portrait_sprites_allocate_and_use_caller_positions();
  test_four_portrait_sprite_allocation_rolls_back_on_shortage();
  test_four_portrait_sprites_reject_invalid_thread_and_actor_list();
  test_four_portrait_sprite_teardown_is_idempotent();
  test_four_portrait_sprite_teardown_requires_original_owner();
  test_four_portrait_sprite_teardown_accepts_prior_partial_cleanup();
  puts("Four Survivors portrait primitives: 8/8 tests passed");
  return 0;
}
