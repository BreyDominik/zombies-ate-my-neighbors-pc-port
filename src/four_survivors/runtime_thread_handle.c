#include "runtime_thread_handle.h"

#include "port/level_scene.h"
#include "port/thread.h"
#include "runtime_binding.h"

static bool low_slot_valid(int scheduler_slot) {
  return scheduler_slot >= 0 &&
         scheduler_slot < (int)(THREAD_SPAWN_LOW_SLOTS * 2) &&
         scheduler_slot % (int)PLAYER_RUNTIME_THREAD_SLOT_STRIDE == 0;
}

PlayerRuntimeThreadHandleResult player_runtime_capture_spawned_thread(
    const Wram *wram, const Rom *rom, int scheduler_slot,
    PlayerRuntimeThreadHandle *handle) {
  if (wram == NULL || rom == NULL || handle == NULL)
    return PLAYER_RUNTIME_THREAD_HANDLE_ERROR_NULL_ARGUMENT;
  *handle = (PlayerRuntimeThreadHandle){0};
  if (!low_slot_valid(scheduler_slot))
    return PLAYER_RUNTIME_THREAD_HANDLE_ERROR_INVALID_SLOT;

  const uint32_t slot = (uint32_t)scheduler_slot;
  if ((wram_r16(wram, W_THREAD_WAIT + slot) & 0x8000u) == 0)
    return PLAYER_RUNTIME_THREAD_HANDLE_ERROR_NOT_LIVE;

  if (wram_r16(wram, W_THREAD_ENTRY + slot) !=
          (uint16_t)(PLAYER_THREAD - 1u) ||
      wram_r16(wram, W_THREAD_ENTRY_BANK + slot) != PLAYER_THREAD_BANK)
    return PLAYER_RUNTIME_THREAD_HANDLE_ERROR_NOT_PLAYER_ENTRY;

  if (!rom_has(rom, THREAD_SP_TABLE + slot, 2u) ||
      !rom_has(rom, THREAD_DP_TABLE + slot, 2u))
    return PLAYER_RUNTIME_THREAD_HANDLE_ERROR_ROM_TABLE;

  const uint16_t expected_sp = rom_word(rom, THREAD_SP_TABLE + slot);
  const uint16_t expected_dp = rom_word(rom, THREAD_DP_TABLE + slot);
  const uint16_t actual_sp = wram_r16(wram, W_THREAD_SP + slot);
  if (expected_sp == 0 || actual_sp != expected_sp)
    return PLAYER_RUNTIME_THREAD_HANDLE_ERROR_STACK_MISMATCH;

  const uint16_t actual_dp =
      wram_r16(wram, (uint32_t)actual_sp + 1u);
  if (expected_dp < 0x0100u || expected_dp > 0x0800u ||
      (expected_dp & 0x007fu) != 0 || actual_dp != expected_dp)
    return PLAYER_RUNTIME_THREAD_HANDLE_ERROR_DIRECT_PAGE;

  handle->scheduler_slot = scheduler_slot;
  handle->direct_page = actual_dp;
  handle->initial_stack = actual_sp;
  return PLAYER_RUNTIME_THREAD_HANDLE_OK;
}
