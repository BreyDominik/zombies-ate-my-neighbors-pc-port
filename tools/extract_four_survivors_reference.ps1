[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string]$RomPath,

    [string]$AssetsExe,

    [string]$OutputDirectory
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot

if (-not $AssetsExe) {
    $AssetsExe = Join-Path $root 'build\zamn_assets.exe'
}
if (-not $OutputDirectory) {
    $OutputDirectory = Join-Path $root 'four-survivors-local-extracts'
}

$rom = (Resolve-Path -LiteralPath $RomPath).Path
$assets = (Resolve-Path -LiteralPath $AssetsExe).Path
$output = [System.IO.Path]::GetFullPath($OutputDirectory)
$levelsDirectory = Join-Path $output 'levels'
$archive = Join-Path $root 'four-survivors-local-extracts.zip'
if (Test-Path -LiteralPath $archive) {
    Remove-Item -LiteralPath $archive -Force
}

if (-not (Test-Path -LiteralPath $rom -PathType Leaf)) {
    throw "ROM file not found: $rom"
}
if (-not (Test-Path -LiteralPath $assets -PathType Leaf)) {
    throw "Asset tool not found: $assets. Build the port first with tools/build.ps1."
}

New-Item -ItemType Directory -Force -Path $levelsDirectory | Out-Null
Get-ChildItem -LiteralPath $levelsDirectory -Filter 'level-??-*.txt' -File |
    Remove-Item -Force
$oldFailures = Join-Path $output 'failures.txt'
if (Test-Path -LiteralPath $oldFailures) {
    Remove-Item -LiteralPath $oldFailures -Force
}

$romHash = (Get-FileHash -LiteralPath $rom -Algorithm SHA256).Hash
$toolHash = (Get-FileHash -LiteralPath $assets -Algorithm SHA256).Hash
$manifest = @(
    'Zombies Ate My Neighbors: Four Survivors — local reference extraction'
    "Generated: $(Get-Date -Format o)"
    "ROM filename: $(Split-Path -Leaf $rom)"
    "ROM SHA-256: $romHash"
    "Asset tool: $(Split-Path -Leaf $assets)"
    "Asset tool SHA-256: $toolHash"
    'Commands: zamn_assets level and zamn_assets actors'
    'Coverage: levels 1 through 56'
    'ROM contents are not copied into this output.'
)
$manifest | Set-Content -LiteralPath (Join-Path $output 'manifest.txt') -Encoding UTF8

$failures = [System.Collections.Generic.List[string]]::new()
$commands = @(
    @{ Name = 'level'; Suffix = 'layout' },
    @{ Name = 'actors'; Suffix = 'placements' }
)

foreach ($level in 1..56) {
    foreach ($command in $commands) {
        $fileName = 'level-{0:D2}-{1}.txt' -f $level, $command.Suffix
        $destination = Join-Path $levelsDirectory $fileName
        Write-Host ("[{0}/56] {1} level {0}" -f $level, $command.Name)

        $result = & $assets $command.Name $rom "$level" 2>&1
        $exitCode = $LASTEXITCODE
        $reportText = ($result | Out-String).TrimEnd()
        Set-Content -LiteralPath $destination -Value $reportText -Encoding UTF8

        $reportIsEmpty = [string]::IsNullOrWhiteSpace($reportText)
        if ($exitCode -ne 0) {
            $failures.Add("$($command.Name) level $level (exit $exitCode)")
        }
        elseif ($reportIsEmpty) {
            $failures.Add("$($command.Name) level $level (empty report)")
        }
    }
}

$reports = @(Get-ChildItem -LiteralPath $levelsDirectory -Filter 'level-??-*.txt' -File)
if ($reports.Count -ne 112) {
    $failures.Add("expected 112 reports, found $($reports.Count)")
}

if ($failures.Count -gt 0) {
    $failurePath = Join-Path $output 'failures.txt'
    $failures | Set-Content -LiteralPath $failurePath -Encoding UTF8
    throw "Extraction finished with $($failures.Count) failure(s). See $failurePath."
}

Compress-Archive -Path (Join-Path $output '*') -DestinationPath $archive -Force

Write-Host ''
Write-Host 'Extraction complete: 56 level layouts and 56 placement reports.' -ForegroundColor Green
Write-Host "Reports: $output"
Write-Host "Archive: $archive"
Write-Host 'The ROM itself was not copied or modified.'
