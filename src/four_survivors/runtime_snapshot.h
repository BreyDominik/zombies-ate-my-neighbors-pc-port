#ifndef ZAMN_FOUR_SURVIVORS_RUNTIME_SNAPSHOT_H
#define ZAMN_FOUR_SURVIVORS_RUNTIME_SNAPSHOT_H

#include "runtime_binding.h"
#include "session.h"
#include "port/wram.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  PlayerId id;
  bool registered;
  bool active;
  bool alive;
  bool runtime_bound;
  bool position_valid;
  bool camera_eligible;
  bool targetable;
  uint16_t actor_record;
  uint16_t weapon_record;
  int32_t x;
  int32_t y;
} PlayerRuntimeSnapshot;

typedef struct {
  PlayerRuntimeSnapshot players[PLAYER_MANAGER_CAPACITY];
  uint32_t registered_count;
  uint32_t active_count;
  uint32_t bound_count;
  uint32_t position_count;
  uint32_t targetable_count;
} FourSurvivorsRuntimeSnapshot;

/*
 * Resolve actual actor-record handles through the registry and read their
 * position/flags from legacy WRAM. No handle is derived from PlayerId.
 * Camera eligibility does not require the draw bit (e.g. blinking actors);
 * AI targetability mirrors actor_nearest's active+draw filtering.
 */
bool four_survivors_runtime_snapshot_build(
    const FourSurvivorsSession *session,
    const PlayerRuntimeRegistry *registry, const Wram *wram,
    FourSurvivorsRuntimeSnapshot *snapshot);

#ifdef __cplusplus
}
#endif

#endif
