# Four Survivors selection-cycle queue

## Purpose

`selection_cycle.*` provides independent pending weapon/item cycle requests for all four logical PlayerIds. It replaces the two-entry indexing model only within the isolated Four Survivors layer; it does not modify or call the legacy `player_cycle_request()` queue in `src/port/player.c`.

## Contract

- Four player entries, indexed by stable `PlayerId`.
- Two independent channels per player: weapon and item.
- Signed pending step count, saturated at -3..+3.
- A request accepts only direction -1 or +1 and refreshes that player's 12-frame expiry.
- The age operation is called once per game frame. When one player's timer expires, both of that player's channels are cleared; other players are unaffected.
- `take()` consumes exactly one step in the pending direction and moves the count one unit toward zero.
- Save/restore copies pending steps. Restore validates the entire matrix before copying pending steps and deliberately leaves expiry counters unchanged, matching the legacy save/restore contract.
- The queue is owned by `FourSurvivorsSession`; session frame advancement ages it, and player deactivation/unregistration clears that player's pending requests.
- Invalid player/channel/direction inputs fail closed; invalid restore is atomic.

The 12-frame expiry and three-request saturation match the constants documented for the original frontend queue. The implementation gives Four Survivors four independent logical entries rather than reusing the legacy two-entry array.

## Deliberate limits

- This module does not poll SDL or assign devices.
- It does not interpret button bits or choose actual inventory slots.
- It is not yet called by the player-thread frame routine.
- It does not change P1/P2 legacy input, WRAM, ROM tables, movie/replay formats or the original two-player cycle queue.
- The caller must serialize access; the module contains no synchronization.

## Tests

Eight ROM-free tests cover four-player isolation, channel independence, saturation, per-player expiry, TTL refresh, one-step consumption, save/restore atomicity, per-player clearing and invalid arguments. The target is included in the headless CI workflow.
