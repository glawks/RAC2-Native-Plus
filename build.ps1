# SPDX-License-Identifier: GPL-3.0-only
# Copyright (c) 2026 glawks
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
$lock = Get-Content (Join-Path $PSScriptRoot 'sdk.lock') -Raw | ConvertFrom-Json
$v = $lock.version
$cache = Join-Path $env:LOCALAPPDATA 'ForgeDock\sdk-cache'
function Find-Sdk($root) {
    if (-not $root -or -not (Test-Path $root)) { return $null }
    if (Test-Path (Join-Path $root 'cmake\OpenRACModConfig.cmake')) { return (Resolve-Path $root).Path }
    $f = Get-ChildItem -Path $root -Filter OpenRACModConfig.cmake -File -Recurse -ErrorAction SilentlyContinue | Where-Object { $_.Directory.Name -eq 'cmake' } | Select-Object -First 1
    if ($f) { return $f.Directory.Parent.FullName }
    return $null
}
$sdk = Find-Sdk $env:OPENRAC_SDK
if (-not $sdk) { $sdk = Find-Sdk (Join-Path $PSScriptRoot '.sdk') }
if (-not $sdk) { $sdk = Find-Sdk (Join-Path $cache "openrac-mod-sdk-$v") }
if (-not $sdk) {
    New-Item -ItemType Directory -Force -Path $cache | Out-Null
    $zip=Join-Path $cache "openrac-mod-sdk-$v.zip"
    $hash=$lock.sha256
    if (-not (Test-Path $zip) -or (Get-FileHash $zip -Algorithm SHA256).Hash.ToLower() -ne $hash) {
        Invoke-WebRequest -UseBasicParsing ($lock.url) -OutFile $zip
    }
    if ((Get-FileHash $zip -Algorithm SHA256).Hash.ToLower() -ne $hash) { throw 'SDK SHA256 mismatch' }
    $dest=Join-Path $cache "openrac-mod-sdk-$v"
    Expand-Archive $zip -DestinationPath $dest -Force
    $sdk=Find-Sdk $dest
}
if (-not $sdk) { throw 'SDK not found. Set OPENRAC_SDK to the unpacked SDK folder.' }
$header=Join-Path $sdk 'include\openrac\openrac_mod.h'
if (-not (Select-String -Path $header -Pattern '^#define OPENRAC_MOD_API_MINOR 42\b' -Quiet)) { throw 'Use SDK 1.42.0 for this test' }
Write-Host "SDK: $sdk"
cmake -S . -B build -A x64 "-DOpenRACMod_DIR=$sdk\cmake" -DBUILD_TESTING=ON
if ($LASTEXITCODE) { exit $LASTEXITCODE }
cmake --build build --config Release
if ($LASTEXITCODE) { exit $LASTEXITCODE }
ctest --test-dir build -C Release --output-on-failure
if ($LASTEXITCODE) { exit $LASTEXITCODE }
$package=Join-Path $PSScriptRoot 'build\package\native_plus'
if (-not (Test-Path (Join-Path $package 'lib\windows-x86_64\native_plus.dll'))) { throw 'Expected Windows DLL missing' }
Get-ChildItem (Join-Path $PSScriptRoot "build\generated-fonts") -Filter "*-OFL.txt" -ErrorAction SilentlyContinue | Copy-Item -Destination $package -Force
Copy-Item -Path (Join-Path $PSScriptRoot 'LICENSE'), (Join-Path $PSScriptRoot 'NOTICE.md'), (Join-Path $PSScriptRoot 'build\xBRZ-LICENSE.txt') -Destination $package -Force
if (Test-Path 'build\Potrace-COPYING.txt') { Copy-Item 'build\Potrace-COPYING.txt' -Destination $package -Force }
# PLKSR weights are embedded in the DLL: ship their MIT licence beside it.
if (Test-Path 'build\plksr\plksr-rep.bin') {
    Copy-Item 'licenses\PLKSR-LICENSE.txt' -Destination $package -Force
    Copy-Item 'licenses\PLKSR-LICENSE.txt' -Destination (Join-Path $package 'lib\windows-x86_64') -Force
}
$modVersion = (Get-Content (Join-Path $PSScriptRoot 'openrac-mod.json') -Raw | ConvertFrom-Json).version
New-Item -ItemType Directory -Force dist | Out-Null
Compress-Archive -Path "$package\*" -DestinationPath "dist\rac2-native-plus-$modVersion-windows-x86_64.zip" -Force
Write-Host 'Release ZIP created in dist.'
