#ifndef ZAMN_FOUR_SURVIVORS_RUNTIME_THREAD_HANDLE_H
#define ZAMN_FOUR_SURVIVORS_RUNTIME_THREAD_HANDLE_H

#include "port/wram.h"
#include "assets/rom.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  int scheduler_slot;       /* doubled byte offset returned by thread_spawn_low */
  uint16_t direct_page;     /* captured from the newly-created thread stack frame */
  uint16_t initial_stack;   /* initial stack pointer selected by the ROM table */
} PlayerRuntimeThreadHandle;

typedef enum {
  PLAYER_RUNTIME_THREAD_HANDLE_OK = 0,
  PLAYER_RUNTIME_THREAD_HANDLE_ERROR_NULL_ARGUMENT,
  PLAYER_RUNTIME_THREAD_HANDLE_ERROR_INVALID_SLOT,
  PLAYER_RUNTIME_THREAD_HANDLE_ERROR_NOT_LIVE,
  PLAYER_RUNTIME_THREAD_HANDLE_ERROR_NOT_PLAYER_ENTRY,
  PLAYER_RUNTIME_THREAD_HANDLE_ERROR_ROM_TABLE,
  PLAYER_RUNTIME_THREAD_HANDLE_ERROR_STACK_MISMATCH,
  PLAYER_RUNTIME_THREAD_HANDLE_ERROR_DIRECT_PAGE
} PlayerRuntimeThreadHandleResult;

/*
 * Capture the actual direct page selected for a freshly spawned legacy player
 * thread. The helper cross-checks the live scheduler slot, stored entry/bank,
 * initial stack pointer, the direct-page value written into that stack frame,
 * and the ROM's per-slot tables. It does not allocate or mutate WRAM.
 *
 * Call immediately after thread_spawn_low(..., PLAYER_THREAD, ...), before the
 * thread is resumed and changes its saved stack state.
 */
PlayerRuntimeThreadHandleResult player_runtime_capture_spawned_thread(
    const Wram *wram, const Rom *rom, int scheduler_slot,
    PlayerRuntimeThreadHandle *handle);

#ifdef __cplusplus
}
#endif

#endif
