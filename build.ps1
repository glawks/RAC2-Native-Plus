# SPDX-License-Identifier: GPL-3.0-only
# Copyright (c) 2026 glawks
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
$lock = Get-Content (Join-Path $PSScriptRoot 'sdk.lock') -Raw | ConvertFrom-Json
$v = $lock.version
function Find-Sdk($root) {
    if (-not $root -or -not (Test-Path $root)) { return $null }
    if (Test-Path (Join-Path $root 'cmake\OpenRACModConfig.cmake')) { return (Resolve-Path $root).Path }
    $f = Get-ChildItem -Path $root -Filter OpenRACModConfig.cmake -File -Recurse -ErrorAction SilentlyContinue | Where-Object { $_.Directory.Name -eq 'cmake' } | Select-Object -First 1
    if ($f) { return $f.Directory.Parent.FullName }
    return $null
}
$sdk = Find-Sdk $env:OPENRAC_SDK
if (-not $sdk) {
    # tools/fetch_sdk.py gets the commit sdk.lock pins, with Git, and keeps it in .sdk.
    foreach ($tool in 'python', 'git') {
        if (-not (Get-Command $tool -ErrorAction SilentlyContinue)) { throw "Fetching the SDK needs $tool on PATH. Or set OPENRAC_SDK to an unpacked SDK folder." }
    }
    $fetched = python (Join-Path $PSScriptRoot 'tools\fetch_sdk.py')
    if ($LASTEXITCODE) { throw "SDK $v could not be fetched" }
    $sdk = Find-Sdk ($fetched | Select-Object -Last 1)
}
if (-not $sdk) { throw 'SDK not found. Set OPENRAC_SDK to the unpacked SDK folder.' }
$header=Join-Path $sdk 'include\openrac\openrac_mod.h'
$minor = [int](Select-String -Path $header -Pattern '^#define OPENRAC_MOD_API_MINOR (\d+)').Matches[0].Groups[1].Value
if ($minor -lt 42) { throw 'Native+ needs OpenRAC Mod SDK 1.42 or later' }
if ($minor -lt 43) { Write-Warning "This SDK is 1.$minor. Without 1.43, Video, Keyboard and mouse and other mods' settings stay OpenRAC's own." }
Write-Host "SDK: $sdk"
cmake -S . -B build -A x64 "-DOpenRACMod_DIR=$sdk\cmake" -DBUILD_TESTING=ON
if ($LASTEXITCODE) { exit $LASTEXITCODE }
cmake --build build --config Release
if ($LASTEXITCODE) { exit $LASTEXITCODE }
ctest --test-dir build -C Release --output-on-failure
if ($LASTEXITCODE) { exit $LASTEXITCODE }
$package=Join-Path $PSScriptRoot 'build\package\native_plus'
if (-not (Test-Path (Join-Path $package 'lib\windows-x86_64\native_plus.dll'))) { throw 'Expected Windows DLL missing' }
# CMake has already put the licence notices beside the manifest.
$modVersion = (Get-Content (Join-Path $PSScriptRoot 'openrac-mod.json') -Raw | ConvertFrom-Json).version
New-Item -ItemType Directory -Force dist | Out-Null
Compress-Archive -Path "$package\*" -DestinationPath "dist\rac2-native-plus-$modVersion-windows-x86_64.zip" -Force
Write-Host 'Release ZIP created in dist.'
