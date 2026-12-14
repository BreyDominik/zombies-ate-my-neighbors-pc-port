#ifndef ZAMN_FOUR_SURVIVORS_HUD_SNAPSHOT_H
#define ZAMN_FOUR_SURVIVORS_HUD_SNAPSHOT_H

#include "session.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  PlayerId id;
  bool visible;
  bool active;
  uint64_t score;
  uint32_t lives;
  uint32_t health;
  uint32_t rescued_count;
  uint16_t selected_weapon;
  uint16_t selected_item;
} PlayerHudView;

typedef struct {
  PlayerHudView players[PLAYER_MANAGER_CAPACITY];
  size_t visible_count;
  size_t active_count;
} FourSurvivorsHudSnapshot;

/*
 * Copy a read-only four-player HUD view from the native session stores.
 * Registered players are visible; ACTIVE is exposed separately so the
 * renderer can decide how to represent READY/dead/disconnected states.
 * This module chooses no panel layout, sprites, palette or WRAM mapping.
 */
bool four_survivors_hud_snapshot_build(
    const FourSurvivorsSession *session, FourSurvivorsHudSnapshot *snapshot);

#ifdef __cplusplus
}
#endif

#endif
