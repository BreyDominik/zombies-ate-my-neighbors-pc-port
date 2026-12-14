#include "runtime_thread_handle.h"

#include "port/level_scene.h"
#include "port/thread.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
  if (!(condition)) { \
    fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #condition); \
    return false; \
  } \
} while (0)

#define TEST_ROM_SIZE 0x400u

static void set_rom_word(uint8_t *data, uint32_t address, uint16_t value) {
  const uint32_t offset = ((address & 0x7f0000u) >> 1) +
                          (address & 0x007fffu);
  data[offset] = (uint8_t)value;
  data[offset + 1u] = (uint8_t)(value >> 8);
}

static void setup_rom(uint8_t *data, Rom *rom) {
  memset(data, 0, TEST_ROM_SIZE);
  for (int slot = 0; slot < THREAD_SPAWN_LOW_SLOTS * 2; slot += 2) {
    const uint16_t index = (uint16_t)(slot / 2);
    set_rom_word(data, THREAD_SP_TABLE + (uint32_t)slot,
                 (uint16_t)(0x017fu + index * 0x80u));
    set_rom_word(data, THREAD_DP_TABLE + (uint32_t)slot,
                 (uint16_t)(0x0100u + index * 0x80u));
  }
  rom->data = data;
  rom->size = TEST_ROM_SIZE;
}

static bool captures_actual_direct_page_for_spawned_player_thread(void) {
  Wram wram;
  uint8_t data[TEST_ROM_SIZE];
  Rom rom;
  PlayerRuntimeThreadHandle handle;
  memset(&wram, 0, sizeof wram);
  setup_rom(data, &rom);
  const int slot = thread_spawn_low(
      &wram, &rom, PLAYER_THREAD, PLAYER_THREAD_BANK, 0);
  CHECK(slot == 0);
  CHECK(player_runtime_capture_spawned_thread(
            &wram, &rom, slot, &handle) ==
        PLAYER_RUNTIME_THREAD_HANDLE_OK);
  CHECK(handle.scheduler_slot == 0);
  CHECK(handle.direct_page == 0x0100u);
  CHECK(handle.initial_stack == 0x017fu);
  return true;
}

static bool captures_nonzero_low_slot_without_deriving_from_player_id(void) {
  Wram wram;
  uint8_t data[TEST_ROM_SIZE];
  Rom rom;
  PlayerRuntimeThreadHandle handle;
  memset(&wram, 0, sizeof wram);
  setup_rom(data, &rom);
  wram_w16(&wram, W_THREAD_WAIT, THREAD_WAIT_NEW);
  const int slot = thread_spawn_low(
      &wram, &rom, PLAYER_THREAD, PLAYER_THREAD_BANK, 0);
  CHECK(slot == 2);
  CHECK(player_runtime_capture_spawned_thread(
            &wram, &rom, slot, &handle) ==
        PLAYER_RUNTIME_THREAD_HANDLE_OK);
  CHECK(handle.scheduler_slot == 2);
  CHECK(handle.direct_page == 0x0180u);
  CHECK(handle.initial_stack == 0x01ffu);
  return true;
}

static bool rejects_inactive_and_invalid_slots(void) {
  Wram wram;
  uint8_t data[TEST_ROM_SIZE];
  Rom rom;
  PlayerRuntimeThreadHandle handle;
  memset(&wram, 0, sizeof wram);
  setup_rom(data, &rom);
  CHECK(player_runtime_capture_spawned_thread(
            &wram, &rom, 0, &handle) ==
        PLAYER_RUNTIME_THREAD_HANDLE_ERROR_NOT_LIVE);
  CHECK(player_runtime_capture_spawned_thread(
            &wram, &rom, -1, &handle) ==
        PLAYER_RUNTIME_THREAD_HANDLE_ERROR_INVALID_SLOT);
  CHECK(player_runtime_capture_spawned_thread(
            &wram, &rom, 1, &handle) ==
        PLAYER_RUNTIME_THREAD_HANDLE_ERROR_INVALID_SLOT);
  CHECK(player_runtime_capture_spawned_thread(
            &wram, &rom, 30, &handle) ==
        PLAYER_RUNTIME_THREAD_HANDLE_ERROR_INVALID_SLOT);
  return true;
}

static bool rejects_other_thread_entry(void) {
  Wram wram;
  uint8_t data[TEST_ROM_SIZE];
  Rom rom;
  PlayerRuntimeThreadHandle handle;
  memset(&wram, 0, sizeof wram);
  setup_rom(data, &rom);
  CHECK(thread_spawn_low(&wram, &rom, 0x9000u, 0x0080u, 0) == 0);
  CHECK(player_runtime_capture_spawned_thread(
            &wram, &rom, 0, &handle) ==
        PLAYER_RUNTIME_THREAD_HANDLE_ERROR_NOT_PLAYER_ENTRY);
  return true;
}

static bool rejects_mismatched_stack_and_direct_page(void) {
  Wram wram;
  uint8_t data[TEST_ROM_SIZE];
  Rom rom;
  PlayerRuntimeThreadHandle handle;
  memset(&wram, 0, sizeof wram);
  setup_rom(data, &rom);
  CHECK(thread_spawn_low(
            &wram, &rom, PLAYER_THREAD, PLAYER_THREAD_BANK, 0) == 0);
  wram_w16(&wram, W_THREAD_SP, 0x0200u);
  CHECK(player_runtime_capture_spawned_thread(
            &wram, &rom, 0, &handle) ==
        PLAYER_RUNTIME_THREAD_HANDLE_ERROR_STACK_MISMATCH);
  wram_w16(&wram, W_THREAD_SP, 0x017fu);
  wram_w16(&wram, 0x0180u, 0x0200u);
  CHECK(player_runtime_capture_spawned_thread(
            &wram, &rom, 0, &handle) ==
        PLAYER_RUNTIME_THREAD_HANDLE_ERROR_DIRECT_PAGE);
  return true;
}

static bool rejects_missing_rom_tables_and_invalid_arguments(void) {
  Wram wram;
  uint8_t data[TEST_ROM_SIZE];
  Rom rom;
  PlayerRuntimeThreadHandle handle;
  memset(&wram, 0, sizeof wram);
  setup_rom(data, &rom);
  CHECK(thread_spawn_low(
            &wram, &rom, PLAYER_THREAD, PLAYER_THREAD_BANK, 0) == 0);
  Rom short_rom = {data, 0x100u};
  CHECK(player_runtime_capture_spawned_thread(
            &wram, &short_rom, 0, &handle) ==
        PLAYER_RUNTIME_THREAD_HANDLE_ERROR_ROM_TABLE);
  CHECK(player_runtime_capture_spawned_thread(
            NULL, &rom, 0, &handle) ==
        PLAYER_RUNTIME_THREAD_HANDLE_ERROR_NULL_ARGUMENT);
  CHECK(player_runtime_capture_spawned_thread(
            &wram, NULL, 0, &handle) ==
        PLAYER_RUNTIME_THREAD_HANDLE_ERROR_NULL_ARGUMENT);
  CHECK(player_runtime_capture_spawned_thread(
            &wram, &rom, 0, NULL) ==
        PLAYER_RUNTIME_THREAD_HANDLE_ERROR_NULL_ARGUMENT);
  return true;
}

int main(void) {
  const struct { const char *name; bool (*run)(void); } tests[] = {
      {"captures_actual_direct_page_for_spawned_player_thread", captures_actual_direct_page_for_spawned_player_thread},
      {"captures_nonzero_low_slot_without_deriving_from_player_id", captures_nonzero_low_slot_without_deriving_from_player_id},
      {"rejects_inactive_and_invalid_slots", rejects_inactive_and_invalid_slots},
      {"rejects_other_thread_entry", rejects_other_thread_entry},
      {"rejects_mismatched_stack_and_direct_page", rejects_mismatched_stack_and_direct_page},
      {"rejects_missing_rom_tables_and_invalid_arguments", rejects_missing_rom_tables_and_invalid_arguments},
  };
  unsigned passed = 0;
  for (size_t i = 0; i < sizeof tests / sizeof tests[0]; ++i) {
    if (!tests[i].run()) {
      fprintf(stderr, "FAILED: %s\n", tests[i].name);
      return 1;
    }
    ++passed;
  }
  printf("runtime thread handle: %u/%zu tests passed\n", passed,
         sizeof tests / sizeof tests[0]);
  return 0;
}
