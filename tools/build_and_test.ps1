param(
    [string]$QtRoot = "D:\Qt\6.11.1\mingw_64",
    [string]$Compiler = "D:\Qt\Tools\mingw1310_64\bin\g++.exe",
    [string]$Ninja = "D:\Qt\Tools\Ninja\ninja.exe"
)

$ErrorActionPreference = "Stop"
$ProjectRoot = Split-Path -Parent $PSScriptRoot
$BuildDir = Join-Path $ProjectRoot "build"

cmake -S $ProjectRoot -B $BuildDir -G Ninja `
    -DCMAKE_BUILD_TYPE=Debug `
    -DCMAKE_PREFIX_PATH=$QtRoot `
    -DCMAKE_MAKE_PROGRAM=$Ninja `
    -DCMAKE_CXX_COMPILER=$Compiler

cmake --build $BuildDir --parallel 4
$env:PATH = "$QtRoot\bin;$(Split-Path -Parent $Compiler);$env:PATH"
ctest --test-dir $BuildDir --output-on-failure

Write-Host "Build and tests completed."
Write-Host (Join-Path $BuildDir "AuroraPlayer.exe")

