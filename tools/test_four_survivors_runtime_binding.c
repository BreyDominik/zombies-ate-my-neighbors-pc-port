#include "runtime_binding.h"

#include <stdio.h>

#define CHECK(condition) do { \
  if (!(condition)) { \
    fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #condition); \
    return false; \
  } \
} while (0)

static bool binds_actual_handles_without_deriving_from_player_id(void) {
  PlayerRuntimeRegistry registry;
  player_runtime_registry_init(&registry);
  CHECK(player_runtime_registry_bind(&registry, PLAYER_ID_P3, 4, 0x2200,
                                     0x185e + 7 * 0x14) ==
        PLAYER_RUNTIME_BINDING_OK);
  const PlayerRuntimeBinding *binding =
      player_runtime_registry_get(&registry, PLAYER_ID_P3);
  CHECK(binding != NULL && binding->scheduler_slot == 4 &&
        binding->direct_page == 0x2200 &&
        binding->actor_record == 0x185e + 7 * 0x14);
  CHECK(player_runtime_registry_get(&registry, PLAYER_ID_P1) == NULL);
  return true;
}

static bool rejects_invalid_engine_handles(void) {
  PlayerRuntimeRegistry registry;
  player_runtime_registry_init(&registry);
  CHECK(player_runtime_registry_bind(&registry, PLAYER_ID_P1, 30, 0x2000,
                                     0x185e) ==
        PLAYER_RUNTIME_BINDING_ERROR_INVALID_THREAD_SLOT);
  CHECK(player_runtime_registry_bind(&registry, PLAYER_ID_P1, 2, 0x2001,
                                     0x185e) ==
        PLAYER_RUNTIME_BINDING_ERROR_INVALID_DIRECT_PAGE);
  CHECK(player_runtime_registry_bind(&registry, PLAYER_ID_P1, 2, 0x2000,
                                     0x185f) ==
        PLAYER_RUNTIME_BINDING_ERROR_INVALID_ACTOR_RECORD);
  CHECK(player_runtime_registry_bind(&registry, PLAYER_ID_P1, 2, 0x2000,
                                     0x1ade) ==
        PLAYER_RUNTIME_BINDING_ERROR_INVALID_ACTOR_RECORD);
  return true;
}

static bool prevents_handle_aliasing_between_players(void) {
  PlayerRuntimeRegistry registry;
  player_runtime_registry_init(&registry);
  CHECK(player_runtime_registry_bind(&registry, PLAYER_ID_P1, 0, 0x2000,
                                     0x185e) == PLAYER_RUNTIME_BINDING_OK);
  CHECK(player_runtime_registry_bind(&registry, PLAYER_ID_P2, 0, 0x2100,
                                     0x1872) ==
        PLAYER_RUNTIME_BINDING_ERROR_HANDLE_IN_USE);
  CHECK(player_runtime_registry_bind(&registry, PLAYER_ID_P2, 2, 0x2000,
                                     0x1872) ==
        PLAYER_RUNTIME_BINDING_ERROR_HANDLE_IN_USE);
  CHECK(player_runtime_registry_bind(&registry, PLAYER_ID_P2, 2, 0x2100,
                                     0x185e) ==
        PLAYER_RUNTIME_BINDING_ERROR_HANDLE_IN_USE);
  CHECK(player_runtime_registry_bound_count(&registry) == 1u);
  return true;
}

static bool rejects_duplicate_identity_and_preserves_original(void) {
  PlayerRuntimeRegistry registry;
  player_runtime_registry_init(&registry);
  CHECK(player_runtime_registry_bind(&registry, PLAYER_ID_P4, 6, 0x2400,
                                     0x1aca) == PLAYER_RUNTIME_BINDING_OK);
  CHECK(player_runtime_registry_bind(&registry, PLAYER_ID_P4, 8, 0x2500,
                                     0x1ab6) ==
        PLAYER_RUNTIME_BINDING_ERROR_ALREADY_BOUND);
  const PlayerRuntimeBinding *binding =
      player_runtime_registry_get(&registry, PLAYER_ID_P4);
  CHECK(binding != NULL && binding->scheduler_slot == 6 &&
        binding->direct_page == 0x2400 && binding->actor_record == 0x1aca);
  return true;
}

static bool stale_unbind_cannot_release_reused_player_identity(void) {
  PlayerRuntimeRegistry registry;
  player_runtime_registry_init(&registry);
  CHECK(player_runtime_registry_bind(&registry, PLAYER_ID_P2, 2, 0x2200,
                                     0x1872) == PLAYER_RUNTIME_BINDING_OK);
  CHECK(player_runtime_registry_unbind(&registry, PLAYER_ID_P2, 4, 0x2200,
                                       0x1872) ==
        PLAYER_RUNTIME_BINDING_ERROR_STALE_HANDLES);
  CHECK(player_runtime_registry_get(&registry, PLAYER_ID_P2) != NULL);
  CHECK(player_runtime_registry_unbind(&registry, PLAYER_ID_P2, 2, 0x2200,
                                       0x1872) == PLAYER_RUNTIME_BINDING_OK);
  CHECK(player_runtime_registry_get(&registry, PLAYER_ID_P2) == NULL);
  CHECK(player_runtime_registry_bound_count(&registry) == 0u);
  return true;
}

static bool null_and_invalid_ids_are_rejected(void) {
  PlayerRuntimeRegistry registry;
  player_runtime_registry_init(&registry);
  CHECK(player_runtime_registry_bind(NULL, PLAYER_ID_P1, 0, 0x2000,
                                     0x185e) ==
        PLAYER_RUNTIME_BINDING_ERROR_NULL_ARGUMENT);
  CHECK(player_runtime_registry_bind(&registry, (PlayerId)4, 0, 0x2000,
                                     0x185e) ==
        PLAYER_RUNTIME_BINDING_ERROR_INVALID_PLAYER);
  CHECK(player_runtime_registry_unbind(&registry, (PlayerId)4, 0, 0x2000,
                                       0x185e) ==
        PLAYER_RUNTIME_BINDING_ERROR_INVALID_PLAYER);
  CHECK(player_runtime_registry_bound_count(NULL) == 0u);
  return true;
}

int main(void) {
  const struct { const char *name; bool (*run)(void); } tests[] = {
      {"binds_actual_handles_without_deriving_from_player_id", binds_actual_handles_without_deriving_from_player_id},
      {"rejects_invalid_engine_handles", rejects_invalid_engine_handles},
      {"prevents_handle_aliasing_between_players", prevents_handle_aliasing_between_players},
      {"rejects_duplicate_identity_and_preserves_original", rejects_duplicate_identity_and_preserves_original},
      {"stale_unbind_cannot_release_reused_player_identity", stale_unbind_cannot_release_reused_player_identity},
      {"null_and_invalid_ids_are_rejected", null_and_invalid_ids_are_rejected},
  };
  unsigned passed = 0;
  for (size_t i = 0; i < sizeof tests / sizeof tests[0]; ++i) {
    if (!tests[i].run()) {
      fprintf(stderr, "FAILED: %s\n", tests[i].name);
      return 1;
    }
    ++passed;
  }
  printf("runtime binding: %u/%zu tests passed\n", passed,
         sizeof tests / sizeof tests[0]);
  return 0;
}
