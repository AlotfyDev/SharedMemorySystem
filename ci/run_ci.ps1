param(
  [string]$BuildDir = "ci/_build",
  [string]$ArtifactsDir = "ci/artifacts/latest",
  [string]$PerfThresholdsCsv = ""
)

$ErrorActionPreference = "Stop"

function Ensure-Dir([string]$Path) {
  if (-not (Test-Path -LiteralPath $Path)) { New-Item -ItemType Directory -Path $Path | Out-Null }
}

function Invoke-Native([string]$File, [object[]]$ArgList) {
  & $File @ArgList
  if ($LASTEXITCODE -ne 0) {
    throw ("Command failed (" + $LASTEXITCODE + "): " + $File + " " + ($ArgList -join " "))
  }
}

$repoRoot = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot "..")).Path
Set-Location $repoRoot

$buildAbs = (Join-Path $repoRoot $BuildDir)
$artAbs = (Join-Path $repoRoot $ArtifactsDir)

if (Test-Path -LiteralPath $buildAbs) {
  Remove-Item -Recurse -Force -LiteralPath $buildAbs
}
if (Test-Path -LiteralPath $artAbs) {
  Remove-Item -Recurse -Force -LiteralPath $artAbs
}
Ensure-Dir $buildAbs
Ensure-Dir $artAbs

# Full build + tests + runtime runners, with Werror enabled for project targets.
& "tools/build_production_readiness.ps1" `
  -BuildDir $BuildDir `
  -CMakeConfigureArgs @(
    "-DSHM_WARNINGS_AS_ERRORS=ON",
    # Perf thresholds gating is intentionally optional:
    # - CI (clean runners) should emit perf reports without failing on placeholder budgets.
    # - Target HW can pass a calibrated thresholds CSV (see tests/perf/tools/calibrate_perf_thresholds.ps1).
    ("-DSHM_PERF_THRESHOLDS_CSV=" + $PerfThresholdsCsv)
  )

& "tools/export_thin_c_abi_headers.ps1"

# Publish artifacts (CSV/JUnit/DLLs) in one deterministic location.
Ensure-Dir (Join-Path $artAbs "gtest")
Ensure-Dir (Join-Path $artAbs "ffi")
Ensure-Dir (Join-Path $artAbs "perf")
Ensure-Dir (Join-Path $artAbs "durability")
Ensure-Dir (Join-Path $artAbs "bin")
Ensure-Dir (Join-Path $artAbs "include")

Copy-Item -Force -Path "tests/gtest/certification_output/*" -Destination (Join-Path $artAbs "gtest") -ErrorAction SilentlyContinue
Copy-Item -Force -Path "tests/ffi/certification_output/*" -Destination (Join-Path $artAbs "ffi") -ErrorAction SilentlyContinue
Copy-Item -Force -Path "tests/perf/certification_output/*" -Destination (Join-Path $artAbs "perf") -ErrorAction SilentlyContinue
Copy-Item -Force -Path "tests/durability/certification_output/*" -Destination (Join-Path $artAbs "durability") -ErrorAction SilentlyContinue
Copy-Item -Force -Path "artifacts/bin/*" -Destination (Join-Path $artAbs "bin") -ErrorAction SilentlyContinue
Copy-Item -Recurse -Force -Path "artifacts/include/*" -Destination (Join-Path $artAbs "include") -ErrorAction SilentlyContinue

Write-Host "Running artifacts verification + manifest generation..."
& "ci/verify_artifacts.ps1" -ArtifactsDir $ArtifactsDir

$manifestCsv = Join-Path $artAbs "manifest\\Manifest_SHA256.csv"
if (-not (Test-Path -LiteralPath $manifestCsv)) {
  throw "Artifact verification did not produce manifest: $manifestCsv"
}

Write-Host ("CI artifacts published to: " + $artAbs)
