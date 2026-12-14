#include "legacy_adapter.h"

#include <stddef.h>

#define LEGACY_HEALTH_BASE 0x1cb8u
#define LEGACY_WEAPON_BASE 0x1cbcu
#define LEGACY_ITEM_BASE 0x1cc0u
#define LEGACY_WEAPONS_BASE 0x1cccu
#define LEGACY_ITEMS_BASE 0x1d0cu
#define LEGACY_LIVES_BASE 0x1d4cu
#define LEGACY_SCORE_BASE 0x1e72u
#define LEGACY_RESCUED_BASE 0x1f9cu
#define LEGACY_HUD_PANEL_BASE 0x1e88u

LegacyAdapterResult legacy_adapter_resolve(PlayerId player,
                                            LegacyPlayerBinding *out) {
  if (out == NULL) return LEGACY_ADAPTER_ERROR_NULL_ARGUMENT;
  if ((unsigned)player >= PLAYER_MANAGER_CAPACITY)
    return LEGACY_ADAPTER_ERROR_INVALID_PLAYER;
  if (player == PLAYER_ID_P3 || player == PLAYER_ID_P4)
    return LEGACY_ADAPTER_ERROR_UNSUPPORTED_PLAYER;

  const uint8_t logical = (uint8_t)player;
  const uint8_t doubled = (uint8_t)(logical * 2u);
  const uint8_t inventory_stride = (uint8_t)(logical * 0x20u);
  const uint8_t level_stride = (uint8_t)(logical * 4u);
  const uint16_t score_stride = (uint16_t)(logical * 4u);

  *out = (LegacyPlayerBinding){
      .logical_player_index = logical,
      .doubled_player_index = doubled,
      .inventory_stride = inventory_stride,
      .level_record_stride = level_stride,
      .movie_port = logical,
      .health_offset = (uint16_t)(LEGACY_HEALTH_BASE + doubled),
      .selected_weapon_offset = (uint16_t)(LEGACY_WEAPON_BASE + doubled),
      .selected_item_offset = (uint16_t)(LEGACY_ITEM_BASE + doubled),
      .weapons_inventory_offset =
          (uint16_t)(LEGACY_WEAPONS_BASE + inventory_stride),
      .items_inventory_offset =
          (uint16_t)(LEGACY_ITEMS_BASE + inventory_stride),
      .lives_offset = (uint16_t)(LEGACY_LIVES_BASE + doubled),
      .score_offset = (uint16_t)(LEGACY_SCORE_BASE + score_stride),
      .rescued_count_offset = (uint16_t)(LEGACY_RESCUED_BASE + doubled),
      .hud_panel_offset = (uint16_t)(LEGACY_HUD_PANEL_BASE + doubled),
      .hud_side = doubled,
  };
  return LEGACY_ADAPTER_OK;
}
