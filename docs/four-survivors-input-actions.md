# Four Survivors semantic input actions

## Purpose

This module translates normalized action-state bits into per-player rising edges and routes weapon/item cycle presses into the independent four-player selection-cycle queue. It is backend-neutral: SDL, keyboard or controller adapters must translate physical controls into semantic actions before publishing a PlayerInputSample.

## Semantic action bits

| Action | Meaning | Original-game correspondence |
|---|---|---|
| PLAYER_ACTION_CYCLE_WEAPON | Request next weapon | Original player input handler cycles weapons with B. |
| PLAYER_ACTION_CYCLE_ITEM | Request next item | Original player input handler cycles items with A. |
| PLAYER_ACTION_USE_ITEM | Use the selected item | Original player input handler uses the selected item with X. |
| PLAYER_ACTION_FIRE | Fire the selected weapon | Original player input handler fires with Y. |

These are logical actions, not SDL button constants, keyboard keys or SNES port indices. The backend chooses physical mappings. The existing P1/P2 frontend input path and movie/replay format remain unchanged.

## Edge and queue behavior

- The dispatcher keeps the previous action mask independently for P1–P4.
- Only newly pressed bits are reported in pressed_actions; a held action does not generate repeated presses.
- Newly pressed bits accumulate in a per-player frame mask until begin_frame resets it, so a second sample publication in the same frame cannot erase an earlier edge.
- The session exposes the per-frame pressed mask to a future native player-frame consumer.
- A rising CYCLE_WEAPON bit adds one forward weapon-cycle request for that PlayerId.
- A rising CYCLE_ITEM bit adds one forward item-cycle request for that PlayerId.
- The caller invokes the session's explicit selection-application phase after input publication. That phase consumes at most one pending step per active player/channel into the native PlayerGameplayStateStore, which selects only inventory slots with nonzero counts.
- FIRE and USE_ITEM remain semantic edge bits for the future native player-frame consumer; this module does not execute combat or item-use behavior.
- Deactivation and unregistration clear the player's previous action mask and pending cycle requests, so a held control cannot leak across a lifecycle boundary.

Session input publication dispatches these actions after the normalized sample is accepted. A backend should publish one combined sample per player per frame. Re-publishing an unchanged mask does not duplicate cycle requests.

## Deliberate limits

- No SDL polling, device enumeration, hotplug or physical key mapping.
- No direct SNES port writes; P3/P4 never become movie ports 3/4.
- No live weapon inventory mutation or player-thread execution.
- No changes to the original two-player input or replay paths.

## Tests

Seven ROM-free tests cover per-player routing, held-button suppression, release/repress edges, simultaneous semantic actions, per-player reset, frame-scoped edge retention/reset and invalid arguments. Session tests also verify dispatch through normalized input publication and lifecycle cleanup.