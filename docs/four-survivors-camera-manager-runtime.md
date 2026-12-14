# Four Survivors camera manager runtime

## Purpose

`camera_manager.*` composes the port-side four-player group-bounds producer with the configurable Shared/Split hysteresis controller. One update represents one coherent gameplay frame.

## Frame contract

The pure manager accepts four `CameraPlayerPoint` entries in PlayerId order, already expressed in one normalized world-space coordinate system. `camera_manager_update_from_runtime()` is the read-only adapter that builds those entries from `FourSurvivorsRuntimeSnapshot.camera_eligible` actor positions, so blinking players remain in the camera group while inactive/dead/non-world actors are excluded. The manager:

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

Five camera-manager tests cover four-player group bounds driving Shared-to-Split and return transitions, exclusion of inactive players, no-active-player atomic behavior, invalid configuration rejection and null arguments. Runtime-policy adapter tests additionally exercise the full actor-snapshot-to-camera-manager path, including Shared-to-Split and return transitions and no-player state preservation. The modules are included in headless CI.


## Viewport layout validation

`camera_layout.*` validates a caller-supplied partition of the required player mask into one to four non-overlapping viewport rectangles. It checks finite positive screen/rectangle dimensions, screen bounds, player-mask validity, duplicate/missing/unexpected player assignments and rectangle overlap. Rectangles may touch at edges. The validator accepts shared, horizontal, vertical and four-viewport examples, but does not choose any of them or make four-quadrant layout the default.

Nine synthetic tests cover the supported generic layouts, edge contact, overlap, out-of-bounds rectangles, invalid masks/counts/numbers, player assignment errors and null/empty inputs. It is a layout contract validator only; viewport rendering and camera target/zoom calculations remain outstanding.
