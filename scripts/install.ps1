<#
.SYNOPSIS
    Non-destructive installer for SCIT HD Enhanced (v0.1.0-alpha.1).
.DESCRIPTION
    Detects Santa Claus in Trouble (HD), validates SantaClausInTrouble.exe,
    checks for existing d3d9.dll wrappers, supports -DryRun, and records a
    reversible installation manifest.
#>
[CmdletBinding()]
param(
    [string]$GameDir = "",
    [string]$BuildDir = "$PSScriptRoot\..\build\win32-relwithdebinfo",
    [switch]$DryRun,
    [switch]$Force
)

$ErrorActionPreference = "Stop"

function Resolve-GameDirectory {
    param([string]$Explicit)
    if ($Explicit -and (Test-Path $Explicit)) { return (Resolve-Path $Explicit).Path }

    $candidates = @()
    try {
        $steamPath = (Get-ItemProperty "HKCU:\Software\Valve\Steam" -ErrorAction Stop).SteamPath
        if ($steamPath) {
            $candidates += Join-Path $steamPath "steamapps\common\Santa Claus in Trouble"
        }
    } catch {}

    $candidates += "C:\Program Files (x86)\Steam\steamapps\common\Santa Claus in Trouble"
    $candidates += (Resolve-Path "$PSScriptRoot\..\.." -ErrorAction SilentlyContinue).Path

    foreach ($c in $candidates) {
        if ($c -and (Test-Path (Join-Path $c "SantaClausInTrouble.exe"))) {
            return $c
        }
    }
    throw "Could not locate SantaClausInTrouble.exe. Pass -GameDir explicitly."
}

$target = Resolve-GameDirectory -Explicit $GameDir
$exePath = Join-Path $target "SantaClausInTrouble.exe"
$exeHash = (Get-FileHash $exePath -Algorithm SHA256).Hash.ToLowerInvariant()
Write-Host "Target directory : $target"
Write-Host "Executable SHA256: $exeHash"

$proxySrc = Join-Path $BuildDir "d3d9.dll"
$builderSrc = Join-Path $BuildDir "scit-levels.exe"   # v10: builds the Hard chapters in its own process (v9: scit-random.exe)
$cfgSrc = Join-Path $PSScriptRoot "..\config\scit-enhanced.toml"
if (-not (Test-Path $proxySrc)) { throw "Missing built proxy: $proxySrc" }
if (-not (Test-Path $builderSrc)) { throw "Missing built level builder: $builderSrc" }
if (-not (Test-Path $cfgSrc)) { throw "Missing default config: $cfgSrc" }

$existingProxy = Join-Path $target "d3d9.dll"
if ((Test-Path $existingProxy) -and (-not $Force)) {
    throw "Existing d3d9.dll detected at $existingProxy. Aborting to avoid overwriting third-party wrapper (use -Force if intentional)."
}

$manifestPath = Join-Path $target "scit-enhanced-manifest.txt"
$filesToInstall = @(
    @{ Src = $proxySrc; Dst = (Join-Path $target "d3d9.dll"); Overwrite = $true },
    @{ Src = $builderSrc; Dst = (Join-Path $target "scit-levels.exe"); Overwrite = $true },
    @{ Src = $cfgSrc;   Dst = (Join-Path $target "scit-enhanced.toml"); Overwrite = $false }
)

if ($DryRun) {
    Write-Host "[DRY-RUN] Would install:"
    foreach ($item in $filesToInstall) {
        Write-Host "  $($item.Src) -> $($item.Dst)"
    }
    Write-Host "[DRY-RUN] Would write manifest: $manifestPath"
    exit 0
}

$installed = @()
foreach ($item in $filesToInstall) {
    if ((-not $item.Overwrite) -and (Test-Path $item.Dst)) {
        Write-Host "Preserving existing $($item.Dst)"
        continue
    }
    Copy-Item -Path $item.Src -Destination $item.Dst -Force
    $installed += (Split-Path $item.Dst -Leaf)
}
$oldBuilder = Join-Path $target "scit-random.exe"   # v9's name for the builder
if (Test-Path $oldBuilder) { Remove-Item $oldBuilder -Force; Write-Host "Removed the old $oldBuilder" }
$installed += "scit-enhanced-manifest.txt"
$installed | Set-Content -Path $manifestPath -Encoding UTF8
Write-Host "Installation complete. Manifest written to $manifestPath"
