# Collects the built plugin, the standalone app, the installer and the licences into dist\Tidewire-Windows.zip.
# Build first: cmake --build build --config Release --target Tidewire_VST3 Tidewire_Standalone
param([string]$BuildDir = "build")
$ErrorActionPreference = "Stop"
$root = Split-Path $PSScriptRoot -Parent
$release = Join-Path $root "$BuildDir\Tidewire_artefacts\Release"
$stage = Join-Path $root "dist\Tidewire"
if (Test-Path $stage) { Remove-Item $stage -Recurse -Force }
New-Item -ItemType Directory -Force "$stage\docs" | Out-Null
Copy-Item "$release\VST3\Tidewire.vst3" $stage -Recurse
Copy-Item "$release\Standalone\Tidewire.exe" "$stage\Tidewire (standalone).exe"
Copy-Item "$root\install-plugin.bat" "$stage\Install Tidewire.bat"
Copy-Item "$root\scripts\READ ME FIRST.txt" $stage
Copy-Item "$root\LICENSE" "$stage\LICENSE.txt"
Copy-Item "$root\THIRD_PARTY_NOTICES.md" $stage
Copy-Item "$root\docs\licenses" "$stage\docs" -Recurse
$zip = Join-Path $root "dist\Tidewire-Windows.zip"
if (Test-Path $zip) { Remove-Item $zip }
Compress-Archive -Path "$stage\*" -DestinationPath $zip
Get-Item $zip | Select-Object Name, Length
