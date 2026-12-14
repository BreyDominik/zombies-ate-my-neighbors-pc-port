#include "enemy_spawnlist_adapter.h"

#include "player_proximity.h"
#include "port/thread.h"

#include <stddef.h>

static uint16_t field(const Wram *w, uint16_t page, uint16_t offset) {
  return wram_r16(w, (uint16_t)(page + offset));
}

static void set_field(Wram *w, uint16_t page, uint16_t offset, uint16_t value) {
  wram_w16(w, (uint16_t)(page + offset), value);
}

static uint32_t place_at(const Wram *w, uint16_t page, uint8_t bank,
                         uint16_t place) {
  return ((uint32_t)bank << 16) + field(w, page, SPAWNLIST_DP_LIST) +
         (uint32_t)place * SPAWNLIST_PLACE_BYTES;
}

static bool place_readable(const Wram *w, uint16_t page, uint16_t place) {
  const uint32_t at = (uint32_t)field(w, page, SPAWNLIST_DP_LIST) +
                      (uint32_t)place * SPAWNLIST_PLACE_BYTES;
  return place < SPAWNLIST_PLACES_MAX && at >= 0x8000u &&
         at + SPAWNLIST_PLACE_Y + 2u <= 0x10000u;
}

bool four_survivors_spawnlist_frame_supported(const Wram *w, uint16_t page,
                                               uint8_t bank) {
  if (w == NULL || bank < 0x80u || bank > 0x9fu) return false;
  const bool has_nearest =
      field(w, page, SPAWNLIST_DP_DISTANCE) < SPAWNLIST_NEAR;
  return place_readable(w, page, field(w, page, SPAWNLIST_DP_PLACE)) &&
         (!has_nearest ||
          place_readable(w, page, field(w, page, SPAWNLIST_DP_NEAREST)));
}

static void next_place(Wram *w, uint16_t page, uint16_t place) {
  set_field(w, page, SPAWNLIST_DP_PLACE, (uint16_t)(place + 1u));
}

static void start_pass(Wram *w, uint16_t page) {
  set_field(w, page, SPAWNLIST_DP_DISTANCE, 0xffffu);
  set_field(w, page, SPAWNLIST_DP_PLACE, 0u);
}

static void snapshot_candidates(
    const FourSurvivorsRuntimeSnapshot *snapshot,
    PlayerProximityCandidate candidates[PLAYER_MANAGER_CAPACITY]) {
  for (size_t i = 0; i < PLAYER_MANAGER_CAPACITY; ++i) {
    const PlayerRuntimeSnapshot *player = &snapshot->players[i];
    candidates[i].id = (PlayerId)i;
    candidates[i].x = player->x;
    candidates[i].y = player->y;
    candidates[i].present = player->position_valid;
  }
}

SpawnlistFate four_survivors_spawnlist_frame(
    Wram *w, const Rom *rom, uint16_t page, uint8_t bank,
    const FourSurvivorsRuntimeSnapshot *snapshot, SpawnlistLog *log) {
  SpawnlistLog scratch;
  if (log == NULL) log = &scratch;
  *log = (SpawnlistLog){0};
  if (w == NULL || rom == NULL || snapshot == NULL ||
      !four_survivors_spawnlist_frame_supported(w, page, bank))
    return SPAWNLIST_SLEEPS;

  SpawnRoomRegs room;
  spawn_has_room(w, &room);
  if (room.c) {
    log->held = true;
    log->c = true;
    return SPAWNLIST_SLEEPS;
  }

  const uint16_t place = field(w, page, SPAWNLIST_DP_PLACE);
  const uint8_t resting = wram_r8(w, W_SPAWNLIST_REST + place);
  if (resting != 0u) {
    log->rested = true;
    wram_w8(w, W_SPAWNLIST_REST + place, (uint8_t)(resting - 1u));
    next_place(w, page, place);
    return SPAWNLIST_SLEEPS;
  }

  const uint32_t at = place_at(w, page, bank, place);
  set_field(w, page, SPAWNLIST_DP_DOUBLE, (uint16_t)(2u * place));
  if ((rom_word(rom, at) & 0x00ffu) != 0u) {
    PlayerProximityCandidate candidates[PLAYER_MANAGER_CAPACITY] = {0};
    snapshot_candidates(snapshot, candidates);
    const int32_t x = rom_word(rom, at + SPAWNLIST_PLACE_X);
    const int32_t y = rom_word(rom, at + SPAWNLIST_PLACE_Y);
    const PlayerProximityResult nearest =
        player_proximity_nearest_chebyshev(x, y, candidates, false,
                                           PLAYER_PROXIMITY_NONE);
    const uint16_t distance =
        !nearest.found || nearest.distance >= 0xffffu
            ? 0xffffu
            : (uint16_t)nearest.distance;

    log->measured = true;
    log->c = distance >= field(w, page, SPAWNLIST_DP_DISTANCE);
    if (!log->c) {
      log->nearer = true;
      set_field(w, page, SPAWNLIST_DP_DISTANCE, distance);
      set_field(w, page, SPAWNLIST_DP_NEAREST, place);
    }
    next_place(w, page, place);
    return SPAWNLIST_SLEEPS;
  }

  if (field(w, page, SPAWNLIST_DP_DISTANCE) >= SPAWNLIST_NEAR) {
    log->none_near = true;
    log->c = true;
    start_pass(w, page);
    return SPAWNLIST_SLEEPS;
  }

  const uint16_t nearest = field(w, page, SPAWNLIST_DP_NEAREST);
  const uint16_t rest =
      rom_word(rom, place_at(w, page, bank, nearest)) & 0x00ffu;
  set_field(w, page, SPAWNLIST_DP_DOUBLE, (uint16_t)(2u * nearest));
  wram_w8(w, W_SPAWNLIST_REST + nearest, (uint8_t)rest);
  log->rest = rest;
  log->place = nearest;
  log->place_at = (uint16_t)(nearest * SPAWNLIST_PLACE_BYTES);
  return SPAWNLIST_STARTS;
}
