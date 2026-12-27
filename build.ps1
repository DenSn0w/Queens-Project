$ErrorActionPreference = 'Stop'

function Find-Gcc {
    $cmd = Get-Command gcc -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }

    $wingetRoot = Join-Path $env:LOCALAPPDATA 'Microsoft\WinGet\Packages'
    if (Test-Path $wingetRoot) {
        $found = Get-ChildItem $wingetRoot -Recurse -Filter 'gcc.exe' -ErrorAction SilentlyContinue |
                 Select-Object -First 1 -ExpandProperty FullName
        if ($found) { return $found }
    }

    throw "gcc.exe not found. Install WinLibs via winget or add gcc to PATH."
}

$gcc = Find-Gcc
Write-Host "Using compiler: $gcc"
& $gcc --version | Select-Object -First 1

$buildDir = Join-Path $PSScriptRoot 'build'
if (-not (Test-Path $buildDir)) {
    New-Item -ItemType Directory -Path $buildDir | Out-Null
}

$cflags = @('-std=c11', '-Wall', '-Wextra', '-Wpedantic', '-Werror', '-Wshadow', '-O2', '-Iinclude')
$partASrcs = @(
    'src/rng.c',
    'src/representation.c',
    'src/initialization.c',
    'src/fitness.c',
    'src/selection.c',
    'src/validator.c'
)

Write-Host "`nBuilding build/nqueens_part_a.exe ..."
& $gcc @cflags @partASrcs 'src/main_part_a.c' -o 'build/nqueens_part_a.exe' -lm

Write-Host "Building build/test_part_a.exe ..."
& $gcc @cflags @partASrcs 'tests/test_part_a.c' -o 'build/test_part_a.exe' -lm

Write-Host "`nRunning Part A test suite..."
& (Join-Path $buildDir 'test_part_a.exe')
exit $LASTEXITCODE
