param(
    [string]$BuildDir = "build",
    [string]$OutDir = "certification_output"
)

$ErrorActionPreference = "Stop"

$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$buildPath = Join-Path $scriptDir $BuildDir
$outPath = Join-Path $scriptDir $OutDir

New-Item -ItemType Directory -Path $buildPath -Force | Out-Null
New-Item -ItemType Directory -Path $outPath -Force | Out-Null

cmake -S $scriptDir -B $buildPath -G "Ninja"
cmake --build $buildPath

$exe = Join-Path $buildPath "shared_memory_extensions_scenarios.exe"
if (!(Test-Path $exe)) {
    throw "Scenario executable not found: $exe"
}

Push-Location $outPath
try {
    # Run from the output directory so any file-backed artifacts remain contained.
    & $exe "."
} finally {
    Pop-Location
}
