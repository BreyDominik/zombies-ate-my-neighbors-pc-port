# Four Survivors live-input bridge design

## Existing frontend contract

The current interactive frontend in `src/main_sdl.c` has one live-input path and one deterministic movie path.

### Recorded movies

When `have_movie` is true, `tick_input` calls `movie_apply(movie, snes, frame)` and returns immediately. This is intentional: movie playback is the deterministic source for co-simulation and regression. The current file format has two controller tracks, and the original movie path must remain byte-for-byte compatible.

Four-player recording/playback would require a separately versioned format and explicit compatibility tests. It must not be smuggled into the existing two-track format.

### Live keyboard/gamepad input

Without a movie, `tick_input` currently:

1. Calls `pad_poll`, which returns one mask for each of the two legacy ports.
2. Ages and forwards weapon/item cycle hotkeys using doubled player indices `0` and `2`.
3. ORs the two keyboard masks into those same two controller masks.
4. Optionally reads two right-stick aim samples, applies twin-stick behavior, and writes aim to the legacy player routine.
5. Calls `snes_setButtonState` for exactly two SNES controller ports and twelve button bits per port.

The current `PadSet` assigns connected pads to the lowest free legacy port. That is a port-allocation policy, not a stable P1–P4 logical identity system. Keyboard configuration and `key_held` are also sized by `MOVIE_PORTS`.

## Proposed bridge

The new Input Manager is the logical assignment layer; SDL remains the physical device backend. The intended data flow is:

```text
SDL device/keyboard events
        |
        v
SDL backend adapter
  - instance IDs
  - hotplug/disconnect
  - physical-to-action mapping
  - axis normalization
        |
        v
Input Manager
  - explicit PlayerId P1–P4 bindings
  - keyboard enablement
        |
        v
Input Frame
  - one normalized sample per active player/frame
        |
        +------------------------------+
        |                              |
        v                              v
P1/P2 legacy input adapter       P3/P4 native runtime input
  - SNES button mask              - direct PlayerId sample
  - weapon/item cycle             - native actions and axes
  - twin-stick aim                - native aim/movement
        |                              |
        v                              v
two original SNES ports          four-player-aware player runtime
```

## Required adapter responsibilities

1. Use SDL game-controller instance IDs, not transient device-list indices, when assigning devices.
2. Keep keyboard bindings keyed by logical PlayerId, not by `MOVIE_PORTS`.
3. Convert SDL events into one backend-neutral sample for each player. Define the physical button mapping and dead-zone/axis arbitration as explicit configuration or tested policy; do not hide it in the Input Manager.
4. Preserve independent movement and aim axes. Twin-stick must not be collapsed into the SNES button mask before the runtime has consumed its aim vector.
5. For P1/P2, convert normalized actions into the existing twelve-bit SNES masks and route weapon/item cycle and aim through their legacy helpers using doubled indices 0 and 2.
6. For P3/P4, pass the sample to the native player runtime. Never call `snes_setButtonState` for SNES ports 3 or 4.
7. Clear a player's current sample on device disconnect, unassignment, deactivation and frame boundaries.
8. Preserve the `have_movie` early-return path. A movie remains authoritative and is not mixed with live SDL input.

## Unresolved product policies

These must be decided and tested before wiring SDL:

- Whether one keyboard can control one player only or can be shared by multiple logical players.
- Default keyboard assignment and how users reassign it.
- Whether disconnected players remain ACTIVE but input-neutral, or transition to READY.
- Whether gamepad reconnection restores the prior PlayerId binding or requires explicit reassignment.
- Physical button layout and axis dead-zone/threshold values.
- Whether P1/P2 can be remapped to P3/P4 while preserving the legacy two-player path.

The Input Manager deliberately does not decide these policies.

## Validation gates

- Unit-test physical-to-action mapping without SDL hardware.
- Test hotplug and instance-ID stability using synthetic SDL events.
- Verify P1/P2 live input against existing behavior, including keyboard+pad coexistence, twin-stick, cycle hotkeys and unplug cleanup.
- Replay the existing two-port movie corpus unchanged and compare the same WRAM/frame outputs.
- Test P3/P4 input only after native player-thread and actor-record ownership exists.
- Keep SDL/frontend tests separate from headless ROM-free core tests.

## Current status

The Input Manager, Input Frame and Session core are implemented and tested, but the SDL backend adapter is not. The live frontend still writes only two SNES ports. This document is a design boundary, not a claim of four-player live input.
