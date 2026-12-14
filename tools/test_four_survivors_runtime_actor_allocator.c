#include "runtime_actor_allocator.h"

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

#define OWNER_SLOT 0
#define FIRST_RECORD W_ACTOR_SLOTS

static void setup_thread(Wram *wram) {
  memset(wram, 0, sizeof *wram);
  wram_w16(wram, W_THREAD_WAIT + OWNER_SLOT, THREAD_WAIT_NEW);
  wram_w16(wram, W_SCHED_CUR_TASK, OWNER_SLOT);
}

static bool allocates_two_distinct_owned_records(void) {
  Wram wram;
  PlayerRuntimeActorAllocation allocation;
  setup_thread(&wram);
  CHECK(player_runtime_allocate_actor_pair(&wram, OWNER_SLOT, 0x80,
                                           &allocation) ==
        PLAYER_RUNTIME_ACTOR_ALLOCATOR_OK);
  CHECK(allocation.player_record != allocation.weapon_record);
  CHECK((wram_r16(&wram, allocation.player_record + ACTOR_FLAGS) &
         ACTOR_ACTIVE) != 0);
  CHECK((wram_r16(&wram, allocation.weapon_record + ACTOR_FLAGS) &
         ACTOR_ACTIVE) != 0);
  CHECK(wram_r16(&wram, allocation.player_record + ACTOR_THREAD) == OWNER_SLOT);
  CHECK(wram_r16(&wram, allocation.weapon_record + ACTOR_THREAD) == OWNER_SLOT);
  CHECK(actor_list_place(&wram, allocation.player_record) >= 0);
  CHECK(actor_list_place(&wram, allocation.weapon_record) >= 0);
  return true;
}

static bool rejects_invalid_or_unowned_scheduler(void) {
  Wram wram;
  PlayerRuntimeActorAllocation allocation;
  setup_thread(&wram);
  CHECK(player_runtime_allocate_actor_pair(&wram, 1, 0x80, &allocation) ==
        PLAYER_RUNTIME_ACTOR_ALLOCATOR_ERROR_INVALID_THREAD_SLOT);
  CHECK(player_runtime_allocate_actor_pair(&wram, 2, 0x80, &allocation) ==
        PLAYER_RUNTIME_ACTOR_ALLOCATOR_ERROR_THREAD_NOT_LIVE);
  wram_w16(&wram, W_SCHED_CUR_TASK, 2);
  CHECK(player_runtime_allocate_actor_pair(&wram, OWNER_SLOT, 0x80,
                                           &allocation) ==
        PLAYER_RUNTIME_ACTOR_ALLOCATOR_ERROR_NOT_CURRENT_THREAD);
  CHECK(player_runtime_allocate_actor_pair(NULL, OWNER_SLOT, 0x80,
                                           &allocation) ==
        PLAYER_RUNTIME_ACTOR_ALLOCATOR_ERROR_NULL_ARGUMENT);
  return true;
}

static bool full_actor_pool_leaves_list_unchanged(void) {
  Wram wram;
  PlayerRuntimeActorAllocation allocation = {0xaaaa, 0xbbbb};
  setup_thread(&wram);
  uint16_t next = 0;
  for (int i = 0; i < ACTOR_SLOT_COUNT; ++i) {
    uint16_t record = (uint16_t)(W_ACTOR_SLOTS + i * ACTOR_SLOT_STRIDE);
    wram_w16(&wram, record + ACTOR_FLAGS, ACTOR_ACTIVE);
    wram_w16(&wram, record + ACTOR_THREAD, OWNER_SLOT);
    wram_w16(&wram, record + ACTOR_NEXT, next);
    next = record;
  }
  wram_w16(&wram, W_ACTOR_LIST_HEAD, next);
  CHECK(player_runtime_allocate_actor_pair(&wram, OWNER_SLOT, 0x80,
                                           &allocation) ==
        PLAYER_RUNTIME_ACTOR_ALLOCATOR_ERROR_NO_RECORDS);
  CHECK(allocation.player_record == 0 && allocation.weapon_record == 0);
  CHECK(wram_r16(&wram, W_ACTOR_LIST_HEAD) == next);
  return true;
}

static bool second_allocation_failure_rolls_back_first(void) {
  Wram wram;
  PlayerRuntimeActorAllocation allocation;
  setup_thread(&wram);

  /* Keep 31 records live, leaving exactly one free record. */
  uint16_t head = 0;
  for (int i = 1; i < ACTOR_SLOT_COUNT; ++i) {
    uint16_t record = (uint16_t)(W_ACTOR_SLOTS + i * ACTOR_SLOT_STRIDE);
    wram_w16(&wram, record + ACTOR_FLAGS, ACTOR_ACTIVE);
    wram_w16(&wram, record + ACTOR_THREAD, OWNER_SLOT);
    wram_w16(&wram, record + ACTOR_NEXT, head);
    head = record;
  }
  wram_w16(&wram, W_ACTOR_LIST_HEAD, head);

  CHECK(player_runtime_allocate_actor_pair(&wram, OWNER_SLOT, 0x80,
                                           &allocation) ==
        PLAYER_RUNTIME_ACTOR_ALLOCATOR_ERROR_NO_RECORDS);
  CHECK(allocation.player_record == 0 && allocation.weapon_record == 0);
  CHECK(wram_r16(&wram, W_ACTOR_LIST_HEAD) == head);
  CHECK((wram_r16(&wram, FIRST_RECORD + ACTOR_FLAGS) & ACTOR_ACTIVE) == 0);
  CHECK(actor_list_place(&wram, FIRST_RECORD) == -2);
  return true;
}

static bool rollback_failure_returns_diagnostic_record(void) {
  Wram wram;
  PlayerRuntimeActorAllocation allocation = {0, 0};
  setup_thread(&wram);
  for (int i = 1; i < ACTOR_SLOT_COUNT; ++i) {
    uint16_t record = (uint16_t)(W_ACTOR_SLOTS + i * ACTOR_SLOT_STRIDE);
    wram_w16(&wram, record + ACTOR_FLAGS, ACTOR_ACTIVE);
    wram_w16(&wram, record + ACTOR_THREAD, OWNER_SLOT);
  }
  wram_w16(&wram, W_ACTOR_LIST_HEAD, 0x1234u);

  CHECK(player_runtime_allocate_actor_pair(&wram, OWNER_SLOT, 0x80,
                                           &allocation) ==
        PLAYER_RUNTIME_ACTOR_ALLOCATOR_ERROR_ROLLBACK_FAILED);
  CHECK(allocation.player_record == FIRST_RECORD);
  CHECK(allocation.weapon_record == 0u);
  CHECK((wram_r16(&wram, FIRST_RECORD + ACTOR_FLAGS) & ACTOR_ACTIVE) == 0u);
  CHECK(wram_r16(&wram, W_ACTOR_LIST_HEAD) == 0x1234u);
  return true;
}


static bool rejects_corrupt_actor_lists_without_mutation(void) {
  Wram wram;
  PlayerRuntimeActorAllocation allocation = {0};
  setup_thread(&wram);
  wram_w16(&wram, W_ACTOR_LIST_HEAD, 0x1234u);
  CHECK(player_runtime_allocate_actor_pair(&wram, OWNER_SLOT, 0x80,
                                           &allocation) ==
        PLAYER_RUNTIME_ACTOR_ALLOCATOR_ERROR_CORRUPT_ACTOR_LIST);
  CHECK(wram_r16(&wram, W_ACTOR_LIST_HEAD) == 0x1234u);

  setup_thread(&wram);
  wram_w16(&wram, FIRST_RECORD + ACTOR_FLAGS, ACTOR_ACTIVE);
  wram_w16(&wram, FIRST_RECORD + ACTOR_THREAD, OWNER_SLOT);
  CHECK(player_runtime_allocate_actor_pair(&wram, OWNER_SLOT, 0x80,
                                           &allocation) ==
        PLAYER_RUNTIME_ACTOR_ALLOCATOR_ERROR_CORRUPT_ACTOR_LIST);
  CHECK(wram_r16(&wram, W_ACTOR_LIST_HEAD) == 0u);

  setup_thread(&wram);
  wram_w16(&wram, FIRST_RECORD + ACTOR_FLAGS, ACTOR_ACTIVE);
  wram_w16(&wram, FIRST_RECORD + ACTOR_THREAD, OWNER_SLOT);
  wram_w16(&wram, W_ACTOR_LIST_HEAD, FIRST_RECORD);
  wram_w16(&wram, FIRST_RECORD + ACTOR_NEXT, FIRST_RECORD);
  CHECK(player_runtime_allocate_actor_pair(&wram, OWNER_SLOT, 0x80,
                                           &allocation) ==
        PLAYER_RUNTIME_ACTOR_ALLOCATOR_ERROR_CORRUPT_ACTOR_LIST);
  CHECK(wram_r16(&wram, W_ACTOR_LIST_HEAD) == FIRST_RECORD);
  return true;
}

int main(void) {
  const struct { const char *name; bool (*run)(void); } tests[] = {
      {"allocates_two_distinct_owned_records", allocates_two_distinct_owned_records},
      {"rejects_invalid_or_unowned_scheduler", rejects_invalid_or_unowned_scheduler},
      {"full_actor_pool_leaves_list_unchanged", full_actor_pool_leaves_list_unchanged},
      {"second_allocation_failure_rolls_back_first", second_allocation_failure_rolls_back_first},
      {"rejects_corrupt_actor_lists_without_mutation", rejects_corrupt_actor_lists_without_mutation},
      {"rollback_failure_returns_diagnostic_record", rollback_failure_returns_diagnostic_record},
  };
  unsigned passed = 0;
  for (size_t i = 0; i < sizeof tests / sizeof tests[0]; ++i) {
    if (!tests[i].run()) {
      fprintf(stderr, "FAILED: %s\n", tests[i].name);
      return 1;
    }
    ++passed;
  }
  printf("runtime actor allocator: %u/%zu tests passed\n", passed,
         sizeof tests / sizeof tests[0]);
  return 0;
}
