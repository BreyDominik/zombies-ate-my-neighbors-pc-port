#include "runtime_actor_pair.h"

#include "port/oam.h"
#include "port/thread.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
  if (!(condition)) { \
    fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #condition); \
    return false; \
  } \
} while (0)

#define PLAYER_RECORD (W_ACTOR_SLOTS)
#define WEAPON_RECORD (W_ACTOR_SLOTS + ACTOR_SLOT_STRIDE)

static void set_record(Wram *wram, uint16_t record, uint16_t owner,
                       uint16_t next) {
  wram_w16(wram, (uint32_t)record + ACTOR_FLAGS, ACTOR_ACTIVE);
  wram_w16(wram, (uint32_t)record + ACTOR_THREAD, owner);
  wram_w16(wram, (uint32_t)record + ACTOR_NEXT, next);
}

static void setup_valid_pair(Wram *wram) {
  memset(wram, 0, sizeof *wram);
  wram_w16(wram, W_THREAD_WAIT, THREAD_WAIT_NEW);
  set_record(wram, PLAYER_RECORD, 0, WEAPON_RECORD);
  set_record(wram, WEAPON_RECORD, 0, 0);
  wram_w16(wram, W_ACTOR_LIST_HEAD, PLAYER_RECORD);
}

static bool accepts_active_owned_and_linked_pair(void) {
  Wram wram;
  setup_valid_pair(&wram);
  CHECK(player_runtime_validate_actor_pair(
            &wram, 0, PLAYER_RECORD, WEAPON_RECORD) ==
        PLAYER_RUNTIME_ACTOR_PAIR_OK);
  return true;
}

static bool rejects_invalid_or_inactive_scheduler_slot(void) {
  Wram wram;
  setup_valid_pair(&wram);
  CHECK(player_runtime_validate_actor_pair(
            &wram, 1, PLAYER_RECORD, WEAPON_RECORD) ==
        PLAYER_RUNTIME_ACTOR_PAIR_ERROR_INVALID_THREAD_SLOT);
  CHECK(player_runtime_validate_actor_pair(
            &wram, 2, PLAYER_RECORD, WEAPON_RECORD) ==
        PLAYER_RUNTIME_ACTOR_PAIR_ERROR_THREAD_NOT_LIVE);
  CHECK(player_runtime_validate_actor_pair(
            NULL, 0, PLAYER_RECORD, WEAPON_RECORD) ==
        PLAYER_RUNTIME_ACTOR_PAIR_ERROR_NULL_ARGUMENT);
  return true;
}

static bool rejects_invalid_and_aliased_actor_records(void) {
  Wram wram;
  setup_valid_pair(&wram);
  CHECK(player_runtime_validate_actor_pair(
            &wram, 0, 0x1234u, WEAPON_RECORD) ==
        PLAYER_RUNTIME_ACTOR_PAIR_ERROR_INVALID_RECORD);
  CHECK(player_runtime_validate_actor_pair(
            &wram, 0, PLAYER_RECORD, PLAYER_RECORD) ==
        PLAYER_RUNTIME_ACTOR_PAIR_ERROR_RECORD_ALIAS);
  return true;
}

static bool rejects_inactive_actor_records(void) {
  Wram wram;
  setup_valid_pair(&wram);
  wram_w16(&wram, (uint32_t)WEAPON_RECORD + ACTOR_FLAGS, 0);
  CHECK(player_runtime_validate_actor_pair(
            &wram, 0, PLAYER_RECORD, WEAPON_RECORD) ==
        PLAYER_RUNTIME_ACTOR_PAIR_ERROR_RECORD_NOT_ACTIVE);
  return true;
}

static bool rejects_records_owned_by_another_thread(void) {
  Wram wram;
  setup_valid_pair(&wram);
  wram_w16(&wram, (uint32_t)WEAPON_RECORD + ACTOR_THREAD, 2);
  CHECK(player_runtime_validate_actor_pair(
            &wram, 0, PLAYER_RECORD, WEAPON_RECORD) ==
        PLAYER_RUNTIME_ACTOR_PAIR_ERROR_WRONG_OWNER);
  return true;
}

static bool rejects_unlinked_records(void) {
  Wram wram;
  setup_valid_pair(&wram);
  wram_w16(&wram, W_ACTOR_LIST_HEAD, PLAYER_RECORD);
  wram_w16(&wram, (uint32_t)PLAYER_RECORD + ACTOR_NEXT, 0);
  CHECK(player_runtime_validate_actor_pair(
            &wram, 0, PLAYER_RECORD, WEAPON_RECORD) ==
        PLAYER_RUNTIME_ACTOR_PAIR_ERROR_RECORD_NOT_LINKED);
  return true;
}

static bool rejects_corrupt_or_cyclic_actor_lists(void) {
  Wram wram;
  setup_valid_pair(&wram);
  wram_w16(&wram, (uint32_t)WEAPON_RECORD + ACTOR_NEXT, WEAPON_RECORD);
  CHECK(player_runtime_validate_actor_pair(
            &wram, 0, PLAYER_RECORD, WEAPON_RECORD) ==
        PLAYER_RUNTIME_ACTOR_PAIR_ERROR_CORRUPT_ACTOR_LIST);
  setup_valid_pair(&wram);
  wram_w16(&wram, W_ACTOR_LIST_HEAD, 0x1234u);
  CHECK(player_runtime_validate_actor_pair(
            &wram, 0, PLAYER_RECORD, WEAPON_RECORD) ==
        PLAYER_RUNTIME_ACTOR_PAIR_ERROR_CORRUPT_ACTOR_LIST);
  return true;
}

int main(void) {
  const struct { const char *name; bool (*run)(void); } tests[] = {
      {"accepts_active_owned_and_linked_pair", accepts_active_owned_and_linked_pair},
      {"rejects_invalid_or_inactive_scheduler_slot", rejects_invalid_or_inactive_scheduler_slot},
      {"rejects_invalid_and_aliased_actor_records", rejects_invalid_and_aliased_actor_records},
      {"rejects_inactive_actor_records", rejects_inactive_actor_records},
      {"rejects_records_owned_by_another_thread", rejects_records_owned_by_another_thread},
      {"rejects_unlinked_records", rejects_unlinked_records},
      {"rejects_corrupt_or_cyclic_actor_lists", rejects_corrupt_or_cyclic_actor_lists},
  };
  unsigned passed = 0;
  for (size_t i = 0; i < sizeof tests / sizeof tests[0]; ++i) {
    if (!tests[i].run()) {
      fprintf(stderr, "FAILED: %s\n", tests[i].name);
      return 1;
    }
    ++passed;
  }
  printf("runtime actor pair: %u/%zu tests passed\n", passed,
         sizeof tests / sizeof tests[0]);
  return 0;
}
