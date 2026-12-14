#include "runtime_bootstrap.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
  if (!(condition)) { \
    fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #condition); \
    return false; \
  } \
} while (0)

typedef struct {
  unsigned create_calls;
  unsigned destroy_calls;
  bool fail_create;
  unsigned destroy_failures_remaining;
  bool alias_second_player;
  bool invalid_slot_enabled;
  PlayerId invalid_slot_player;
  PlayerRuntimeHandles destroyed[PLAYER_MANAGER_CAPACITY];
} MockEngine;

static bool mock_create(void *context, PlayerId player,
                        PlayerRuntimeHandles *handles) {
  MockEngine *engine = context;
  ++engine->create_calls;
  if (engine->fail_create) return false;
  handles->scheduler_slot = (int)player * 2;
  handles->direct_page = (uint16_t)(0x2000 + (unsigned)player * 0x80);
  handles->actor_record =
      (uint16_t)(PLAYER_RUNTIME_ACTOR_RECORD_BASE +
                 (unsigned)player * 2u * PLAYER_RUNTIME_ACTOR_RECORD_STRIDE);
  handles->weapon_record =
      (uint16_t)(handles->actor_record + PLAYER_RUNTIME_ACTOR_RECORD_STRIDE);
  if (engine->alias_second_player && player == PLAYER_ID_P2)
    handles->scheduler_slot = 0;
  if (engine->invalid_slot_enabled && player == engine->invalid_slot_player)
    handles->scheduler_slot = 30;
  return true;
}

static bool mock_destroy(void *context, PlayerId player,
                         const PlayerRuntimeHandles *handles) {
  MockEngine *engine = context;
  ++engine->destroy_calls;
  if (engine->destroy_failures_remaining != 0u) {
    --engine->destroy_failures_remaining;
    return false;
  }
  engine->destroyed[player] = *handles;
  return true;
}

static bool setup(PlayerRuntimeBootstrap *bootstrap,
                  FourSurvivorsSession *session,
                  PlayerRuntimeRegistry *registry, MockEngine *engine) {
  four_survivors_session_init(session);
  player_runtime_registry_init(registry);
  const PlayerRuntimeBootstrapOps ops = {mock_create, mock_destroy};
  return player_runtime_bootstrap_init(
      bootstrap, session, registry, ops, engine);
}

static bool starts_and_stops_one_player_transactionally(void) {
  PlayerRuntimeBootstrap bootstrap;
  FourSurvivorsSession session;
  PlayerRuntimeRegistry registry;
  MockEngine engine = {0};
  CHECK(setup(&bootstrap, &session, &registry, &engine));
  CHECK(player_runtime_bootstrap_start(
            &bootstrap, PLAYER_ID_P1, 1234, 3, 100) ==
        PLAYER_RUNTIME_BOOTSTRAP_OK);
  const Player *player =
      four_survivors_session_get_player(&session, PLAYER_ID_P1);
  const PlayerRuntimeBinding *binding =
      player_runtime_registry_get(&registry, PLAYER_ID_P1);
  CHECK(player != NULL && player->state == PLAYER_LIFECYCLE_ACTIVE);
  CHECK(binding != NULL && binding->actor_record == 0x185e &&
        binding->weapon_record == 0x1872);
  CHECK(engine.create_calls == 1u && engine.destroy_calls == 0u);
  CHECK(player_runtime_bootstrap_stop(&bootstrap, PLAYER_ID_P1) ==
        PLAYER_RUNTIME_BOOTSTRAP_OK);
  CHECK(engine.destroy_calls == 1u);
  CHECK(player_runtime_registry_bound_count(&registry) == 0u);
  CHECK(four_survivors_session_get_player(&session, PLAYER_ID_P1) == NULL);
  CHECK(player_runtime_bootstrap_live_count(&bootstrap) == 0u);
  return true;
}

static bool engine_create_failure_rolls_back_session_registration(void) {
  PlayerRuntimeBootstrap bootstrap;
  FourSurvivorsSession session;
  PlayerRuntimeRegistry registry;
  MockEngine engine = {.fail_create = true};
  CHECK(setup(&bootstrap, &session, &registry, &engine));
  CHECK(player_runtime_bootstrap_start(
            &bootstrap, PLAYER_ID_P1, 0, 2, 100) ==
        PLAYER_RUNTIME_BOOTSTRAP_ERROR_ENGINE_CREATE);
  CHECK(engine.create_calls == 1u && engine.destroy_calls == 0u);
  CHECK(four_survivors_session_get_player(&session, PLAYER_ID_P1) == NULL);
  CHECK(player_runtime_bootstrap_get(&bootstrap, PLAYER_ID_P1) == NULL);
  return true;
}

static bool invalid_and_aliased_handles_trigger_cleanup_and_rollback(void) {
  PlayerRuntimeBootstrap bootstrap;
  FourSurvivorsSession session;
  PlayerRuntimeRegistry registry;
  MockEngine engine = {
      .invalid_slot_enabled = true,
      .invalid_slot_player = PLAYER_ID_P1};
  CHECK(setup(&bootstrap, &session, &registry, &engine));
  CHECK(player_runtime_bootstrap_start(
            &bootstrap, PLAYER_ID_P1, 0, 2, 100) ==
        PLAYER_RUNTIME_BOOTSTRAP_ERROR_BINDING_REJECTED);
  CHECK(engine.create_calls == 1u && engine.destroy_calls == 1u);
  CHECK(player_runtime_registry_bound_count(&registry) == 0u);
  CHECK(four_survivors_session_get_player(&session, PLAYER_ID_P1) == NULL);

  engine.invalid_slot_enabled = false;
  CHECK(player_runtime_bootstrap_start(
            &bootstrap, PLAYER_ID_P1, 0, 2, 100) ==
        PLAYER_RUNTIME_BOOTSTRAP_OK);
  engine.alias_second_player = true;
  CHECK(player_runtime_bootstrap_start(
            &bootstrap, PLAYER_ID_P2, 0, 2, 100) ==
        PLAYER_RUNTIME_BOOTSTRAP_ERROR_BINDING_REJECTED);
  CHECK(engine.destroy_calls == 2u);
  CHECK(four_survivors_session_get_player(&session, PLAYER_ID_P2) == NULL);
  CHECK(player_runtime_registry_get(&registry, PLAYER_ID_P1) != NULL);
  CHECK(player_runtime_bootstrap_stop(&bootstrap, PLAYER_ID_P1) ==
        PLAYER_RUNTIME_BOOTSTRAP_OK);
  CHECK(engine.destroy_calls == 3u);
  return true;
}

static bool failed_engine_teardown_retains_handles_for_safe_retry(void) {
  PlayerRuntimeBootstrap bootstrap;
  FourSurvivorsSession session;
  PlayerRuntimeRegistry registry;
  MockEngine engine = {.destroy_failures_remaining = 1u};
  CHECK(setup(&bootstrap, &session, &registry, &engine));
  CHECK(player_runtime_bootstrap_start(
            &bootstrap, PLAYER_ID_P3, 50, 2, 90) ==
        PLAYER_RUNTIME_BOOTSTRAP_OK);
  CHECK(player_runtime_bootstrap_stop(&bootstrap, PLAYER_ID_P3) ==
        PLAYER_RUNTIME_BOOTSTRAP_ERROR_ENGINE_TEARDOWN_PENDING);
  const PlayerRuntimeBootstrapSlot *pending =
      player_runtime_bootstrap_get(&bootstrap, PLAYER_ID_P3);
  CHECK(pending != NULL && pending->registered && pending->engine_live &&
        pending->bound && !pending->active);
  CHECK(player_runtime_registry_get(&registry, PLAYER_ID_P3) != NULL);
  CHECK(player_runtime_bootstrap_stop(&bootstrap, PLAYER_ID_P3) ==
        PLAYER_RUNTIME_BOOTSTRAP_OK);
  CHECK(player_runtime_registry_get(&registry, PLAYER_ID_P3) == NULL);
  CHECK(four_survivors_session_get_player(&session, PLAYER_ID_P3) == NULL);
  return true;
}

static bool failed_cleanup_after_binding_rejection_retains_orphan_for_retry(void) {
  PlayerRuntimeBootstrap bootstrap;
  FourSurvivorsSession session;
  PlayerRuntimeRegistry registry;
  MockEngine engine = {
      .alias_second_player = true,
      .destroy_failures_remaining = 1u};
  CHECK(setup(&bootstrap, &session, &registry, &engine));
  CHECK(player_runtime_bootstrap_start(
            &bootstrap, PLAYER_ID_P1, 0, 2, 100) ==
        PLAYER_RUNTIME_BOOTSTRAP_OK);
  CHECK(player_runtime_bootstrap_start(
            &bootstrap, PLAYER_ID_P2, 0, 2, 100) ==
        PLAYER_RUNTIME_BOOTSTRAP_ERROR_ENGINE_TEARDOWN_PENDING);
  const PlayerRuntimeBootstrapSlot *pending =
      player_runtime_bootstrap_get(&bootstrap, PLAYER_ID_P2);
  CHECK(pending != NULL && pending->registered && pending->engine_live &&
        !pending->bound && !pending->active);
  CHECK(player_runtime_bootstrap_live_count(&bootstrap) == 2u);
  CHECK(player_runtime_bootstrap_stop(&bootstrap, PLAYER_ID_P2) ==
        PLAYER_RUNTIME_BOOTSTRAP_OK);
  CHECK(four_survivors_session_get_player(&session, PLAYER_ID_P2) == NULL);
  CHECK(player_runtime_registry_get(&registry, PLAYER_ID_P1) != NULL);
  CHECK(player_runtime_bootstrap_stop(&bootstrap, PLAYER_ID_P1) ==
        PLAYER_RUNTIME_BOOTSTRAP_OK);
  return true;
}

static bool can_start_four_independent_players(void) {
  PlayerRuntimeBootstrap bootstrap;
  FourSurvivorsSession session;
  PlayerRuntimeRegistry registry;
  MockEngine engine = {0};
  CHECK(setup(&bootstrap, &session, &registry, &engine));
  for (unsigned i = 0; i < PLAYER_MANAGER_CAPACITY; ++i)
    CHECK(player_runtime_bootstrap_start(
              &bootstrap, (PlayerId)i, i * 1000u, 3, 100) ==
          PLAYER_RUNTIME_BOOTSTRAP_OK);
  CHECK(player_runtime_bootstrap_live_count(&bootstrap) == 4u);
  CHECK(player_runtime_registry_bound_count(&registry) == 4u);
  for (unsigned i = 0; i < PLAYER_MANAGER_CAPACITY; ++i)
    CHECK(player_runtime_bootstrap_stop(&bootstrap, (PlayerId)i) ==
          PLAYER_RUNTIME_BOOTSTRAP_OK);
  CHECK(player_runtime_bootstrap_live_count(&bootstrap) == 0u);
  CHECK(player_runtime_registry_bound_count(&registry) == 0u);
  return true;
}

static bool rejects_duplicate_start_and_invalid_arguments(void) {
  PlayerRuntimeBootstrap bootstrap;
  FourSurvivorsSession session;
  PlayerRuntimeRegistry registry;
  MockEngine engine = {0};
  CHECK(setup(&bootstrap, &session, &registry, &engine));
  CHECK(player_runtime_bootstrap_start(
            &bootstrap, PLAYER_ID_P4, 0, 2, 100) ==
        PLAYER_RUNTIME_BOOTSTRAP_OK);
  CHECK(player_runtime_bootstrap_start(
            &bootstrap, PLAYER_ID_P4, 0, 2, 100) ==
        PLAYER_RUNTIME_BOOTSTRAP_ERROR_ALREADY_STARTED);
  CHECK(player_runtime_bootstrap_stop(&bootstrap, (PlayerId)4) ==
        PLAYER_RUNTIME_BOOTSTRAP_ERROR_INVALID_PLAYER);
  CHECK(player_runtime_bootstrap_start(
            &bootstrap, (PlayerId)4, 0, 2, 100) ==
        PLAYER_RUNTIME_BOOTSTRAP_ERROR_INVALID_PLAYER);
  CHECK(player_runtime_bootstrap_start(
            NULL, PLAYER_ID_P1, 0, 2, 100) ==
        PLAYER_RUNTIME_BOOTSTRAP_ERROR_NULL_ARGUMENT);
  CHECK(player_runtime_bootstrap_stop(&bootstrap, PLAYER_ID_P4) ==
        PLAYER_RUNTIME_BOOTSTRAP_OK);
  CHECK(player_runtime_bootstrap_stop(&bootstrap, PLAYER_ID_P4) ==
        PLAYER_RUNTIME_BOOTSTRAP_ERROR_NOT_STARTED);
  CHECK(player_runtime_bootstrap_stop(NULL, PLAYER_ID_P1) ==
        PLAYER_RUNTIME_BOOTSTRAP_ERROR_NULL_ARGUMENT);
  return true;
}

int main(void) {
  const struct { const char *name; bool (*run)(void); } tests[] = {
      {"starts_and_stops_one_player_transactionally", starts_and_stops_one_player_transactionally},
      {"engine_create_failure_rolls_back_session_registration", engine_create_failure_rolls_back_session_registration},
      {"invalid_and_aliased_handles_trigger_cleanup_and_rollback", invalid_and_aliased_handles_trigger_cleanup_and_rollback},
      {"failed_engine_teardown_retains_handles_for_safe_retry", failed_engine_teardown_retains_handles_for_safe_retry},
      {"failed_cleanup_after_binding_rejection_retains_orphan_for_retry", failed_cleanup_after_binding_rejection_retains_orphan_for_retry},
      {"can_start_four_independent_players", can_start_four_independent_players},
      {"rejects_duplicate_start_and_invalid_arguments", rejects_duplicate_start_and_invalid_arguments},
  };
  unsigned passed = 0;
  for (size_t i = 0; i < sizeof tests / sizeof tests[0]; ++i) {
    if (!tests[i].run()) {
      fprintf(stderr, "FAILED: %s\n", tests[i].name);
      return 1;
    }
    ++passed;
  }
  printf("runtime bootstrap: %u/%zu tests passed\n", passed,
         sizeof tests / sizeof tests[0]);
  return 0;
}
