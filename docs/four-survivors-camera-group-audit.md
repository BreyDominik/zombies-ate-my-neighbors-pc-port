# Four-player camera follow and group-bounds audit

## Legacy camera behavior

The native `camera_follow_target()` at `$80:A93F` is explicitly two-player:

- If both `W_PLAYER_A_RECORD` and `W_PLAYER_B_RECORD` are nonzero, it computes their midpoint independently on X and Y.
- If only A exists, it follows A.
- If only B exists, it follows B.
- If neither exists, or the camera-held flag is set, it does not produce a target.

The midpoint calculation preserves the original 16-bit SNES arithmetic, including its wrap behavior. The camera then moves one pixel per call toward the target and streams map strips when crossing tile boundaries. The tilemap is a 64x32 toroidal structure rendered as two 32x32 screens.

A four-player camera cannot be implemented by changing the two record pointers to a four-entry loop alone. It must preserve camera-held behavior, map bounds, one-pixel smoothing, tilemap strip allocation, VRAM queue behavior and the original P1/P2 path.

## New camera group bounds module

`camera_group.*` computes the active players' axis-aligned bounding box, span and integer midpoint. It accepts only correctly indexed logical PlayerIds and ignores inactive or misindexed entries.

The module also exposes a viewport-normalized fit metric: the maximum of padded group width divided by viewport width and padded group height divided by viewport height. Values at or below 1 fit the supplied viewport; values above 1 exceed at least one axis. The caller supplies viewport dimensions, padding and the Shared/Split thresholds.

The runtime-policy adapter maps `camera_eligible` PlayerRuntimeSnapshot entries into group points and exposes both `camera_group_fit_metric_from_runtime()` and `camera_manager_update_from_runtime()`. The latter drives the integrated `CameraManager` for one coherent frame, composing bounds, fit metric and the Shared/Split hysteresis controller from actual registered actor positions. The caller must normalize all coordinates into one consistent world-space coordinate system before calling the helper. It does not unwrap 16-bit coordinates across map seams, clamp to map bounds, choose split-screen layouts, calculate per-viewport targets or read/write camera state. The manager now selects the Shared/Split mode from caller-supplied thresholds, but it is not yet called by the live gameplay loop. Runtime-adapter tests verify four-player fit calculation and fail-closed behavior for empty groups or invalid viewports.

Eleven camera-group tests cover two-player and four-player bounds, inactive/misindexed filtering, negative midpoint rounding, extreme signed coordinates, empty groups, a single player, normalized fit metrics, symmetric padding, viewport overflow and invalid viewport/padding inputs. Camera-manager and runtime-adapter suites separately cover mode transitions from live actor snapshots.

## Integration requirements

1. Obtain world positions from actual PlayerRuntime bindings, not from PlayerId-derived handles.
2. Normalize map coordinates and handle wrap/map-boundary semantics before calculating group bounds.
3. Feed the bounds to the existing Shared/Split mode controller using calibrated viewport dimensions and fit thresholds.
4. In Shared mode, follow a group target while preserving the existing camera smoothing and tilemap streaming pipeline.
5. In Split mode, implement and validate layouts separately; no four-quadrant or horizontal/vertical layout is assumed here.
6. Preserve the legacy camera path for original one- and two-player sessions.

## Validation status

Static source audit and isolated geometry/fit tests only. No camera-follow routine, scroll pipeline, map boundary behavior, split-screen layout or gameplay camera was modified.
