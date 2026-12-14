#ifndef ZAMN_FOUR_SURVIVORS_ENEMY_SPAWNLIST_ADAPTER_H
#define ZAMN_FOUR_SURVIVORS_ENEMY_SPAWNLIST_ADAPTER_H

#include "runtime_snapshot.h"
#include "port/spawnlist.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Four-player counterpart to spawnlist_frame(). It preserves the original
 * ROM place format, rest counters, per-frame scan cadence and spawn-capacity
 * gate, replacing only the A/B nearest-player measurement with the supplied
 * four-player runtime snapshot.
 */
bool four_survivors_spawnlist_frame_supported(const Wram *w, uint16_t page,
                                               uint8_t bank);

SpawnlistFate four_survivors_spawnlist_frame(
    Wram *w, const Rom *rom, uint16_t page, uint8_t bank,
    const FourSurvivorsRuntimeSnapshot *snapshot, SpawnlistLog *log);

#ifdef __cplusplus
}
#endif

#endif
