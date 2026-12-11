# Compila Nexora con CMake + Ninja.
# Usa el g++ que está junto a cmake.exe (WinLibs) para no coger el MinGW antiguo de C:\MinGW.
param([ValidateSet('Release', 'Debug')][string]$Config = 'Release', [switch]$Run)

$toolDir = Split-Path (Get-Command cmake).Source
$gxx = Join-Path $toolDir 'g++.exe'
if (-not (Test-Path $gxx)) { $gxx = (Get-Command g++).Source }
$env:PATH = "$toolDir;$env:PATH"

cmake -S $PSScriptRoot -B "$PSScriptRoot/build" -G Ninja "-DCMAKE_BUILD_TYPE=$Config" "-DCMAKE_CXX_COMPILER=$gxx"
if ($LASTEXITCODE) { exit $LASTEXITCODE }
cmake --build "$PSScriptRoot/build"
if ($LASTEXITCODE) { exit $LASTEXITCODE }

Write-Host "`nListo: build\Nexora.exe" -ForegroundColor Green
if ($Run) { Start-Process "$PSScriptRoot/build/Nexora.exe" }
