<#
.SYNOPSIS
    Packages a portable release ZIP and SHA-256 checksums for SCIT HD Enhanced.
#>
[CmdletBinding()]
param(
    [string]$Version = "v0.1.0-alpha.1",
    [string]$BuildDir = "$PSScriptRoot\..\build\win32-relwithdebinfo",
    [string]$OutDir = "$PSScriptRoot\..\dist"
)

$ErrorActionPreference = "Stop"
$proxyDll = Join-Path $BuildDir "d3d9.dll"
if (-not (Test-Path $proxyDll)) { throw "Built d3d9.dll not found at $proxyDll" }

$stage = Join-Path $OutDir "stage-$Version"
if (Test-Path $stage) { Remove-Item $stage -Recurse -Force }
New-Item -ItemType Directory -Force -Path $stage | Out-Null

Copy-Item $proxyDll (Join-Path $stage "d3d9.dll")
Copy-Item (Join-Path $BuildDir "scit-random.exe") (Join-Path $stage "scit-random.exe")
Copy-Item "$PSScriptRoot\..\config\scit-enhanced.toml" (Join-Path $stage "scit-enhanced.toml")
Copy-Item "$PSScriptRoot\..\LICENSE" (Join-Path $stage "LICENSE")
Copy-Item "$PSScriptRoot\..\README.md" (Join-Path $stage "README.md")
Copy-Item "$PSScriptRoot\install.ps1" (Join-Path $stage "install.ps1")
Copy-Item "$PSScriptRoot\uninstall.ps1" (Join-Path $stage "uninstall.ps1")

$zipPath = Join-Path $OutDir "scit-hd-enhanced-$Version-win32.zip"
if (Test-Path $zipPath) { Remove-Item $zipPath -Force }
Compress-Archive -Path "$stage\*" -DestinationPath $zipPath

$shaPath = Join-Path $OutDir "SHA256SUMS.txt"
$lines = @()
foreach ($f in (Get-ChildItem $stage -File)) {
    $h = (Get-FileHash $f.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
    $lines += "$h  $($f.Name)"
}
$zipHash = (Get-FileHash $zipPath -Algorithm SHA256).Hash.ToLowerInvariant()
$lines += "$zipHash  $(Split-Path $zipPath -Leaf)"
$lines | Set-Content -Path $shaPath -Encoding UTF8

Remove-Item $stage -Recurse -Force
Write-Host "Packaged $zipPath"
Write-Host "Checksums -> $shaPath"
