# Four Survivors camera manager runtime

## Purpose

`camera_manager.*` composes the port-side four-player group-bounds producer with the configurable Shared/Split hysteresis controller. One update represents one coherent gameplay frame.

## Frame contract

The caller supplies four `CameraPlayerPoint` entries in PlayerId order, already expressed in one normalized world-space coordinate system. The manager:

1. Computes min/max bounds and midpoint from every active, correctly indexed player.
2. Computes the normalized fit ratio using caller-supplied viewport width/height and symmetric world-space padding.
3. Advances the Shared/Split controller once with that metric.
4. Returns the bounds, metric and resulting mode together as one frame result.

The manager does not unwrap map-seam coordinates. Callers must normalize coordinates consistently before passing them in. Inactive players are excluded by the group-bounds producer; policy for disconnected/out players remains caller-owned.

## Configuration

No game-specific values are embedded. The caller supplies:
- viewport dimensions;
- horizontal and vertical padding;
- split-entry and shared-return thresholds;
- consecutive-frame confirmation counts;
- initial camera mode.

The return threshold must be strictly lower than the split-entry threshold. Invalid dimensions, padding, thresholds or frame counts are rejected during initialization. The controller retains the existing hysteresis and interrupted-condition reset behavior.

## Error behavior

- No active players: return `CAMERA_MANAGER_ERROR_NO_ACTIVE_PLAYERS`; do not advance the mode controller or modify the caller's output frame.
- Invalid configuration or fit metric: fail closed.
- Output is written only after bounds, metric and mode update all succeed.

## Deliberate limits

This is a decision/input module, not a camera renderer. It does not:
- choose two versus four split viewports;
- calculate per-viewport camera targets, zoom or smoothing;
- move player groups or enforce tethering;
- define how Out/Disconnected players affect camera membership;
- select numerical thresholds for the actual game;
- integrate with the live gameplay loop or original A/B camera routine.

The four-quadrant layout remains unconfirmed. A later renderer integration must measure real viewport dimensions and player motion, select thresholds from gameplay evidence, and preserve the original one-/two-player camera path.

## Tests

Five synthetic tests cover four-player group bounds driving Shared-to-Split and return transitions, exclusion of inactive players, no-active-player atomic behavior, invalid configuration rejection and null arguments. The module is included in headless CI.
