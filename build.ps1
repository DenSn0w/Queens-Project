$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot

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
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host "Building build/test_part_a.exe ..."
& $gcc @cflags @partASrcs 'tests/test_part_a.c' -o 'build/test_part_a.exe' -lm
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

$partBSrcs = @(
    'src/crossover.c', 'src/mutation.c', 'src/replacement.c', 'src/logging.c',
    'src/ga_solver.c', 'src/batch_experiments.c'
)

Write-Host "Building build/nqueens.exe ..."
& $gcc @cflags @partASrcs @partBSrcs 'src/main.c' -o 'build/nqueens.exe' -lm
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host "Building build/test_part_b.exe ..."
& $gcc @cflags @partASrcs @partBSrcs 'tests/test_part_b.c' -o 'build/test_part_b.exe' -lm
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host "`nRunning Part A test suite..."
& (Join-Path $buildDir 'test_part_a.exe')
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
Write-Host "Running Part B test suite..."
& (Join-Path $buildDir 'test_part_b.exe')
exit $LASTEXITCODE
