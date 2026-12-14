#include "legacy_adapter.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
  if (!(condition)) { \
    fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #condition); \
    return 1; \
  } \
} while (0)

static int p1_mapping_is_exact(void) {
  LegacyPlayerBinding b;
  memset(&b, 0xa5, sizeof b);
  CHECK(legacy_adapter_resolve(PLAYER_ID_P1, &b) == LEGACY_ADAPTER_OK);
  CHECK(b.logical_player_index == 0);
  CHECK(b.doubled_player_index == 0);
  CHECK(b.inventory_stride == 0);
  CHECK(b.level_record_stride == 0);
  CHECK(b.movie_port == 0);
  CHECK(b.health_offset == 0x1cb8);
  CHECK(b.selected_weapon_offset == 0x1cbc);
  CHECK(b.selected_item_offset == 0x1cc0);
  CHECK(b.weapons_inventory_offset == 0x1ccc);
  CHECK(b.items_inventory_offset == 0x1d0c);
  CHECK(b.lives_offset == 0x1d4c);
  CHECK(b.score_offset == 0x1e72);
  CHECK(b.rescued_count_offset == 0x1f9c);
  CHECK(b.hud_panel_offset == 0x1e88);
  CHECK(b.hud_side == 0);
  return 0;
}

static int p2_mapping_is_exact(void) {
  LegacyPlayerBinding b;
  CHECK(legacy_adapter_resolve(PLAYER_ID_P2, &b) == LEGACY_ADAPTER_OK);
  CHECK(b.logical_player_index == 1);
  CHECK(b.doubled_player_index == 2);
  CHECK(b.inventory_stride == 0x20);
  CHECK(b.level_record_stride == 4);
  CHECK(b.movie_port == 1);
  CHECK(b.health_offset == 0x1cba);
  CHECK(b.selected_weapon_offset == 0x1cbe);
  CHECK(b.selected_item_offset == 0x1cc2);
  CHECK(b.weapons_inventory_offset == 0x1cec);
  CHECK(b.items_inventory_offset == 0x1d2c);
  CHECK(b.lives_offset == 0x1d4e);
  CHECK(b.score_offset == 0x1e76);
  CHECK(b.rescued_count_offset == 0x1f9e);
  CHECK(b.hud_panel_offset == 0x1e8a);
  CHECK(b.hud_side == 2);
  return 0;
}

static int p3_p4_are_not_mapped_to_legacy_storage(void) {
  LegacyPlayerBinding b;
  memset(&b, 0x5a, sizeof b);
  LegacyPlayerBinding before = b;
  CHECK(legacy_adapter_resolve(PLAYER_ID_P3, &b) ==
        LEGACY_ADAPTER_ERROR_UNSUPPORTED_PLAYER);
  CHECK(memcmp(&b, &before, sizeof b) == 0);
  CHECK(legacy_adapter_resolve(PLAYER_ID_P4, &b) ==
        LEGACY_ADAPTER_ERROR_UNSUPPORTED_PLAYER);
  CHECK(memcmp(&b, &before, sizeof b) == 0);
  return 0;
}

static int invalid_arguments_are_rejected(void) {
  LegacyPlayerBinding b;
  CHECK(legacy_adapter_resolve(PLAYER_ID_P1, NULL) ==
        LEGACY_ADAPTER_ERROR_NULL_ARGUMENT);
  CHECK(legacy_adapter_resolve((PlayerId)99, &b) ==
        LEGACY_ADAPTER_ERROR_INVALID_PLAYER);
  return 0;
}

int main(void) {
  int failures = 0;
  failures += p1_mapping_is_exact();
  failures += p2_mapping_is_exact();
  failures += p3_p4_are_not_mapped_to_legacy_storage();
  failures += invalid_arguments_are_rejected();
  if (failures != 0) return 1;
  puts("legacy adapter: 4/4 tests passed");
  return 0;
}
