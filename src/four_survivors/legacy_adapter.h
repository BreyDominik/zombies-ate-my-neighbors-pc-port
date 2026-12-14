#ifndef ZAMN_FOUR_SURVIVORS_LEGACY_ADAPTER_H
#define ZAMN_FOUR_SURVIVORS_LEGACY_ADAPTER_H

#include "player_manager.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Describes the original two-player SNES/WRAM interface for P1 and P2.
 * This is metadata only: resolving a binding does not read or write WRAM.
 */
typedef struct {
  uint8_t logical_player_index;
  uint8_t doubled_player_index;
  uint8_t inventory_stride;
  uint8_t level_record_stride;
  uint8_t movie_port;

  uint16_t health_offset;
  uint16_t selected_weapon_offset;
  uint16_t selected_item_offset;
  uint16_t weapons_inventory_offset;
  uint16_t items_inventory_offset;
  uint16_t lives_offset;
  uint16_t score_offset;
  uint16_t rescued_count_offset;
  uint16_t hud_panel_offset;
  uint16_t hud_side;
} LegacyPlayerBinding;

typedef enum {
  LEGACY_ADAPTER_OK = 0,
  LEGACY_ADAPTER_ERROR_NULL_ARGUMENT,
  LEGACY_ADAPTER_ERROR_INVALID_PLAYER,
  LEGACY_ADAPTER_ERROR_UNSUPPORTED_PLAYER
} LegacyAdapterResult;

/*
 * Resolve the audited legacy mapping.
 *
 * P1/P2 map to the two original movie/controller ports and two legacy player
 * records. P3/P4 are deliberately unsupported: callers must keep their state
 * in native Four Survivors storage and must not synthesize WRAM/movie offsets.
 */
LegacyAdapterResult legacy_adapter_resolve(PlayerId player,
                                            LegacyPlayerBinding *out);

#ifdef __cplusplus
}
#endif

#endif
