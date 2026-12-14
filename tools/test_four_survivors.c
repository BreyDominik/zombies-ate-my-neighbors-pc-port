#include "four_survivors/player_manager.h"

#include <assert.h>
#include <stdio.h>

static PlayerRuntimeBinding binding_for(unsigned player) {
  const PlayerRuntimeBinding binding = {
      .page = (uint16_t)(0x0100u + player * 0x80u),
      .actor_record = (uint16_t)(0x0200u + player * 0x10u),
      .thread_slot = (int16_t)player,
  };
  return binding;
}

static void test_initial_state(void) {
  PlayerManager manager;
  player_manager_init(&manager);
  assert(player_manager_active_count(&manager) == 0);
  assert(player_manager_active_mask(&manager) == 0);
  for (int i = 0; i < 4; ++i) {
    const PlayerRuntimeSlot* slot =
        player_manager_get(&manager, (PlayerId)i);
    assert(slot != NULL);
    assert(slot->state == PLAYER_SLOT_UNREGISTERED);
    assert(slot->binding.page == PLAYER_RUNTIME_NO_ADDRESS);
    assert(slot->binding.actor_record == PLAYER_RUNTIME_NO_ADDRESS);
    assert(slot->binding.thread_slot == PLAYER_RUNTIME_NO_THREAD);
  }
}

static void test_register_all_four(void) {
  PlayerManager manager;
  player_manager_init(&manager);
  for (int i = 0; i < 4; ++i)
    assert(player_manager_register(&manager, (PlayerId)i));
  for (int i = 0; i < 4; ++i)
    assert(player_manager_get(&manager, (PlayerId)i)->state ==
           PLAYER_SLOT_READY);
  assert(!player_manager_register(&manager, PLAYER_ID_P1));
}

static void test_activation_and_mask(void) {
  PlayerManager manager;
  player_manager_init(&manager);
  for (int i = 0; i < 4; ++i)
    assert(player_manager_register(&manager, (PlayerId)i));
  for (int i = 0; i < 4; ++i)
    assert(player_manager_activate(&manager, (PlayerId)i, binding_for(i)));

  assert(player_manager_active_count(&manager) == 4);
  assert(player_manager_active_mask(&manager) == 0x0f);
  for (int i = 0; i < 4; ++i) {
    const PlayerRuntimeSlot* slot =
        player_manager_get(&manager, (PlayerId)i);
    assert(slot->binding.page == binding_for(i).page);
    assert(slot->binding.actor_record == binding_for(i).actor_record);
    assert(slot->binding.thread_slot == i);
  }
}

static void test_invalid_transitions(void) {
  PlayerManager manager;
  player_manager_init(&manager);
  assert(!player_manager_activate(&manager, PLAYER_ID_P1, binding_for(0)));
  assert(!player_manager_unregister(&manager, PLAYER_ID_P1));
  assert(player_manager_register(&manager, PLAYER_ID_P1));
  assert(!player_manager_activate(
      &manager, PLAYER_ID_P1,
      (PlayerRuntimeBinding){.page = PLAYER_RUNTIME_NO_ADDRESS,
                             .actor_record = 0x200,
                             .thread_slot = 0}));
  assert(!player_manager_activate(
      &manager, PLAYER_ID_P1,
      (PlayerRuntimeBinding){.page = 0x100,
                             .actor_record = PLAYER_RUNTIME_NO_ADDRESS,
                             .thread_slot = 0}));
  assert(!player_manager_activate(
      &manager, PLAYER_ID_P1,
      (PlayerRuntimeBinding){.page = 0x100,
                             .actor_record = 0x200,
                             .thread_slot = -1}));
  assert(!player_manager_deactivate(&manager, PLAYER_ID_P1));
  assert(player_manager_get(&manager, PLAYER_ID_P1)->state ==
         PLAYER_SLOT_READY);
}

static void test_deactivate_unregister_and_reregister(void) {
  PlayerManager manager;
  player_manager_init(&manager);
  assert(player_manager_register(&manager, PLAYER_ID_P3));
  const uint32_t first_generation =
      player_manager_get(&manager, PLAYER_ID_P3)->generation;
  assert(player_manager_activate(&manager, PLAYER_ID_P3, binding_for(2)));
  assert(!player_manager_unregister(&manager, PLAYER_ID_P3));
  assert(player_manager_deactivate(&manager, PLAYER_ID_P3));
  assert(player_manager_active_count(&manager) == 0);
  assert(player_manager_get(&manager, PLAYER_ID_P3)->binding.page ==
         PLAYER_RUNTIME_NO_ADDRESS);
  assert(player_manager_unregister(&manager, PLAYER_ID_P3));
  assert(player_manager_register(&manager, PLAYER_ID_P3));
  assert(player_manager_get(&manager, PLAYER_ID_P3)->generation >
         first_generation);
}

static void test_null_and_out_of_range(void) {
  PlayerManager manager;
  player_manager_init(&manager);
  assert(!player_manager_register(NULL, PLAYER_ID_P1));
  assert(!player_manager_register(&manager, (PlayerId)4));
  assert(!player_manager_activate(&manager, (PlayerId)-1, binding_for(0)));
  assert(player_manager_get(NULL, PLAYER_ID_P1) == NULL);
  assert(player_manager_get(&manager, (PlayerId)4) == NULL);
  assert(player_manager_active_count(NULL) == 0);
  assert(player_manager_active_mask(NULL) == 0);
  assert(!player_manager_is_active(NULL, PLAYER_ID_P1));
}

static void test_partial_player_sets(void) {
  PlayerManager manager;
  player_manager_init(&manager);
  assert(player_manager_register(&manager, PLAYER_ID_P1));
  assert(player_manager_register(&manager, PLAYER_ID_P4));
  assert(player_manager_activate(&manager, PLAYER_ID_P1, binding_for(0)));
  assert(player_manager_activate(&manager, PLAYER_ID_P4, binding_for(3)));
  assert(player_manager_active_count(&manager) == 2);
  assert(player_manager_active_mask(&manager) == 0x09);
  assert(player_manager_is_active(&manager, PLAYER_ID_P1));
  assert(!player_manager_is_active(&manager, PLAYER_ID_P2));
  assert(!player_manager_is_active(&manager, PLAYER_ID_P3));
  assert(player_manager_is_active(&manager, PLAYER_ID_P4));
}

int main(void) {
  test_initial_state();
  test_register_all_four();
  test_activation_and_mask();
  test_invalid_transitions();
  test_deactivate_unregister_and_reregister();
  test_null_and_out_of_range();
  test_partial_player_sets();
  puts("Four Survivors player manager: all tests passed.");
  return 0;
}
