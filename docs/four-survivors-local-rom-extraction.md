# Local ROM reference extraction for Four Survivors

This is the single local data-gathering step prepared for the first Windows session. It uses the user's own legally obtained ROM in place and never copies ROM bytes into the repository or the output archive.

## Prerequisites

1. Build the port and asset tool with PowerShell:
   `pwsh tools/build.ps1`
2. Keep the original ROM on the local computer. Do not upload or commit it.

## Run

From the repository root:

```powershell
pwsh tools/extract_four_survivors_reference.ps1 -RomPath "C:\Path\To\Zombies Ate My Neighbors.sfc"
```

Optional overrides:

```powershell
pwsh tools/extract_four_survivors_reference.ps1 `
  -RomPath "C:\Path\To\Zombies Ate My Neighbors.sfc" `
  -AssetsExe ".\build\zamn_assets.exe" `
  -OutputDirectory ".\four-survivors-local-extracts"
```

## Output

The script runs the existing `zamn_assets level` and `zamn_assets actors` commands for every level from 1 to 56. It records:

- Level record addresses and parsed header fields, including the two original start-coordinate pairs.
- All actor, victim, victim-tail spawn and object placement records.
- ROM and asset-tool SHA-256 hashes for reproducibility.

It writes 112 non-empty text reports, a manifest and `four-survivors-local-extracts.zip`. Before creating the archive, the script verifies the report count and rejects empty outputs or nonzero tool exits. The archive contains reports only; it does not contain the ROM, extracted graphics, music or other copyrighted assets. Windows CI also runs the script against a mock asset tool and verifies that all 112 reports are archived while the dummy ROM is excluded.

Send the ZIP back in this conversation when it is available. The reports will let us inspect all original level start positions and placement data in one pass, without asking you to run 56 separate commands.

## What this does not extract

It does not extract the full character animation/metasprite tables, determine new P3/P4 spawn coordinates, or validate gameplay. Those require additional ROM-backed tracing after the level data is reviewed. No P3/P4 coordinates are invented by this script.


## Automated validation

The PowerShell parser check and a Windows CI end-to-end run with a mock asset executable both pass. The mock run exercises all 112 command invocations, report-count/nonempty checks, ZIP creation and verification that the ROM is not archived. This validates the script mechanics, not the user's ROM contents or the correctness of ROM-derived data. The actual extraction against the local cartridge remains pending.
