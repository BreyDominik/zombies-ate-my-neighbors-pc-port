# Four Survivors lobby state core

## Purpose

`FourSurvivorsLobby` provides a ROM-independent state model for up to four local logical players. It coordinates join state, selected portrait-character IDs and readiness. It does not render a lobby, poll devices, create runtime actors, start a level or access WRAM/ROM/SDL.

## Rules and configuration

- The caller explicitly chooses whether duplicate portrait-character selections are allowed at initialization.
- The built-in portrait roster is the two IDs accepted by the original portrait-copy guard: 0 and 2. This is not a claim about gameplay sprite/animation support.
- Each joined player must select a portrait ID before becoming ready.
- A ready player cannot change their selection until they become unready.
- Character cycling supports forward/backward wraparound and skips already-claimed portrait IDs when duplicate selection is disabled.
- Leaving clears that player's ready state and portrait selection.
- Start eligibility requires a caller-supplied minimum player count from 1 through 4 and every currently joined player to be ready.
- Players who have not joined do not block start eligibility once the configured minimum is met.

The minimum player count is an explicit argument rather than an assumed requirement. The module does not decide whether a given game mode requires one, two or four participants.

## Identity boundary

Lobby slot identity is the stable logical `PlayerId` P1–P4. The selected portrait ID is a separate display choice and may be duplicated only when the caller enables that policy. Neither value is a runtime scheduler handle, collision owner or score-side identity. The original two-player portrait renderer still supports only two screen positions; this module does not extend it.

## Tests

Thirteen ROM-free tests additionally cover lobby-level forward/reverse character cycling, ready-state lockout, no-available-character handling and invalid directions. The target is part of the headless CI workflow.
