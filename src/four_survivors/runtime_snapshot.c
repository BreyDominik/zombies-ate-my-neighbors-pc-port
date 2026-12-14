#include "runtime_snapshot.h"

#include "port/oam.h"

#include <string.h>

bool four_survivors_runtime_snapshot_build(
    const FourSurvivorsSession *session,
    const PlayerRuntimeRegistry *registry, const Wram *wram,
    FourSurvivorsRuntimeSnapshot *snapshot) {
  if (session == NULL || registry == NULL || wram == NULL || snapshot == NULL)
    return false;

  memset(snapshot, 0, sizeof *snapshot);
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    PlayerRuntimeSnapshot *view = &snapshot->players[i];
    view->id = (PlayerId)i;

    const Player *player =
        four_survivors_session_get_player(session, (PlayerId)i);
    if (player == NULL) continue;

    view->registered = true;
    ++snapshot->registered_count;
    view->active = player->state == PLAYER_LIFECYCLE_ACTIVE;
    if (view->active) ++snapshot->active_count;

    const PlayerGameplayState *gameplay =
        four_survivors_session_get_gameplay(session, (PlayerId)i);
    if (gameplay == NULL) return false;
    view->alive = gameplay->health != 0;

    const PlayerRuntimeBinding *binding =
        player_runtime_registry_get(registry, (PlayerId)i);
    if (binding == NULL) continue;

    view->runtime_bound = true;
    ++snapshot->bound_count;
    view->actor_record = binding->actor_record;
    view->weapon_record = binding->weapon_record;

    const uint16_t flags =
        wram_r16(wram, (uint32_t)binding->actor_record + ACTOR_FLAGS);
    view->x = wram_r16(wram, (uint32_t)binding->actor_record + ACTOR_X);
    view->y = wram_r16(wram, (uint32_t)binding->actor_record + ACTOR_Y);

    view->position_valid =
        view->active && view->alive && (flags & ACTOR_ACTIVE) != 0 &&
        (flags & ACTOR_SCREEN_SPACE) == 0;
    view->camera_eligible = view->position_valid;
    view->targetable =
        view->position_valid && (flags & ACTOR_DRAW) != 0;
    if (view->position_valid) ++snapshot->position_count;
    if (view->targetable) ++snapshot->targetable_count;
  }
  return true;
}
