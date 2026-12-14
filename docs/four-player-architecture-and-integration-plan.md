# Four-player architecture and staged integration plan

## 1. Architectural rule

Four Survivors must add four *logical* players without pretending the SNES
cartridge has four native controller ports or four player records. The native
runtime owns the new player identities and state. The legacy SNES-compatible
layer remains a two-player adapter until every extension has a proven mapping.

The architecture is split into independently testable services:

| Service | Owns | Must not own |
|---|---|---|
| Player Manager | Stable P1–P4 identities and lifecycle | SDL devices, WRAM, actor allocation |
| Player Runtime Adapter | Native actor/page/thread bindings | Controller policy or scoring rules |
| Input Manager | Device assignment and normalized actions | SNES movie-port count |
| Player State Store | Health, lives, score, rescues, inventory | Legacy WRAM layout |
| Cooperative Logic | Active-player queries, proximity and target selection | Actor creation or camera rendering |
| Spawn Manager | Safe P1–P4 spawn candidates | ROM record mutation |
| Camera Manager | Grouping, split/merge hysteresis and framing | Player lifecycle |
| HUD Manager | Per-player presentation and layout | Authoritative score/life state |
| Legacy Compatibility Layer | P1/P2 projection into existing routines | P3/P4 identity storage |
| Capacity Monitor | Thread, slot and spawn-load telemetry | Silent scheduler limit changes |

## 2. Ownership and data flow

1. The Player Manager registers P1–P4 and tracks lifecycle.
2. The Input Manager maps physical devices to stable PlayerIds and publishes
   normalized actions.
3. The Runtime Adapter creates or tears down native player actors and binds
   page/actor/thread references to the manager.
4. The Player State Store owns each player's health, lives, score, rescues,
   weapons and inventory.
5. Cooperative Logic queries the active roster and state store to select
   partners, targets and rescue ownership.
6. Spawn Manager validates level positions before activation.
7. Camera and HUD consume read-only snapshots from the player/state services.
8. The Compatibility Layer exposes only the P1/P2 view required by legacy
   routines and preserves the original WRAM contract.

Services should communicate through narrow C APIs and immutable snapshots
where practical. No service should infer a player's identity from array order
outside the Player Manager's explicit PlayerId mapping.

## 3. Lifecycle contract

The initial registry supports:

`UNREGISTERED -> READY -> ACTIVE -> READY -> UNREGISTERED`

- READY means the identity exists but has no live actor binding.
- ACTIVE means the runtime adapter has supplied a valid page, actor record and
  scheduler-thread slot.
- The manager does not allocate or free those resources.
- Deactivation must follow actor/thread teardown; unregistering an ACTIVE slot
  is rejected.
- Registration generations distinguish a reused slot from a stale binding.

The first implementation is intentionally single-threaded. If input, rendering
or simulation later access it concurrently, synchronization must be introduced
at the owning game-loop boundary rather than hidden inside the manager.

## 4. Input model

The Input Manager will use one normalized action frame per PlayerId. It must
represent more than the original 12-bit pad mask:

- directional movement;
- primary and secondary buttons;
- twin-stick aim vector;
- weapon and item cycling;
- item use;
- pause/menu actions and frontend requests;
- edge-triggered press versus held state.

The legacy adapter projects only P1/P2 into the two existing SNES ports.
P3/P4 actions must be consumed by native handlers and must never be written to
nonexistent SNES ports. Existing movie/replay files and `MOVIE_PORTS = 2`
remain unchanged.

## 5. State model

The native Player State Store is authoritative for four players. The initial
fields are health, lives, score, rescues, selected weapon/item and inventories.
It must not reuse unverified WRAM offsets.

For P1/P2, an adapter mirrors only fields whose legacy addresses and lifetimes
have been traced. P3/P4 remain native. The normal rescue event and the
score-threshold bonus that grants an extra neighbour are separate events and
must be counted separately in tests.

## 6. Spawn model

The original level header has two spawn coordinate pairs. P3/P4 therefore need
native candidate generation.

The Spawn Manager must:
- retain original P1/P2 coordinates;
- derive additional candidates deterministically from validated map geometry;
- reject out-of-bounds, blocked and overlapping positions;
- apply a minimum separation from active players and relevant hazards;
- return failure explicitly if it cannot find a safe set.

No spawn offset, distance or fallback is final until it has been tested across
all 56 levels with the user's local ROM. A failed safe-spawn search must not
silently place a player inside terrain.

## 7. Camera and HUD

Camera Manager policy is fixed by the project requirements:
- shared camera while the group remains within the merge threshold;
- split camera after separation exceeds a distinct split threshold;
- merge back only after a smaller merge threshold is crossed;
- hysteresis prevents rapid split/merge oscillation.

The exact split layout (two panels versus four quadrants), thresholds, dead
zones and smoothing remain implementation choices to validate. The HUD must
present four independent score/life states without changing their authoritative
storage.

## 8. Capacity and failure policy

The existing scheduler has 24 total slots, a low-spawn path that searches the
first 15 slots, a live-thread ceiling of 18 and a weighted spawn ceiling of
138. A player page contributes 28 weighted units. Four pages would account for
112 units before other actors and tasks.

These constants are not permission to increase limits. Capacity Monitor must
record spawn-load high-water mark, live thread count, low-slot availability and
spawn delays. Runtime tests must cover normal play, dense scenes, bosses,
transitions and simultaneous activity. If capacity is exhausted, activation
must fail cleanly; no slot may be overwritten.

## 9. Integration gates

### Gate A — isolated services
- Player Manager lifecycle and tests.
- Player State Store and tests.
- Input normalization and tests.
- No engine integration.

### Gate B — legacy-preserving adapter
- Keep one-/two-player behavior byte-compatible.
- Project P1/P2 identity into the existing two-player routines.
- Run the existing ROM-free suite and co-simulation comparisons.

### Gate C — native actor creation
- Add P3/P4 actor/page creation without extending SNES WRAM arrays.
- Add deterministic spawn validation.
- Measure scheduler capacity before enabling four-player gameplay.

### Gate D — gameplay services
- Extend enemy targeting, partner proximity, collisions and rescue attribution.
- Add four-player HUD and hybrid camera.
- Keep legacy movie and save-state compatibility.

### Gate E — release readiness
- Run all-level spawn validation and extended runtime sessions.
- Test controller disconnect/reconnect and player drop-in/drop-out.
- Verify performance and resource ceilings.
- Audit notices, third-party licenses and distribution contents.

A gate is not complete because code compiles alone. Each requires tests at the
level of behavior it claims to preserve.

## 10. Current status

- Gate A: Player Manager v0.1 and Player State Store v0.1 implemented in
  isolation; their ROM-free test executables are included in headless CI,
  pending execution.
- Gate A: Input Manager, Spawn Manager, Cooperative Logic, Camera Manager and
  HUD Manager remain separate tasks. Player State Store is not yet wired to
  gameplay events.
- Gates B–E: not started.
- The existing P1/P2 engine path is unchanged by the native registry PR.
