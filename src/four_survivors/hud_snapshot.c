#include "hud_snapshot.h"

#include <string.h>

bool four_survivors_hud_snapshot_build(
    const FourSurvivorsSession *session, FourSurvivorsHudSnapshot *snapshot) {
  if (session == NULL || snapshot == NULL) return false;

  memset(snapshot, 0, sizeof *snapshot);
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    PlayerHudView *view = &snapshot->players[i];
    view->id = (PlayerId)i;

    const Player *player =
        four_survivors_session_get_player(session, (PlayerId)i);
    if (player == NULL) continue;

    const PlayerState *score_lives =
        four_survivors_session_get_score_lives(session, (PlayerId)i);
    const PlayerGameplayState *gameplay =
        four_survivors_session_get_gameplay(session, (PlayerId)i);
    if (score_lives == NULL || gameplay == NULL) return false;

    view->visible = true;
    view->active = player->state == PLAYER_LIFECYCLE_ACTIVE;
    view->score = score_lives->score;
    view->lives = score_lives->lives;
    view->health = gameplay->health;
    view->rescued_count = gameplay->rescued_count;
    view->selected_weapon = gameplay->selected_weapon;
    view->selected_item = gameplay->selected_item;
    ++snapshot->visible_count;
    if (view->active) ++snapshot->active_count;
  }
  return true;
}
