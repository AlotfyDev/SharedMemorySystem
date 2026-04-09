param(
  [string]$BuildDir = "tmp_validation/build_gtest",
  [string]$OutCsv = "tests/perf/Perf_Thresholds.calibrated.csv",
  [double]$HeadroomP95 = 1.50,
  [double]$HeadroomP99 = 2.00,
  [int]$Iters = 5000,
  [int]$Repeats = 5,
  [int]$PauseMs = 50
)

$ErrorActionPreference = "Stop"

function Ensure-Dir([string]$Path) {
  if (-not (Test-Path -LiteralPath $Path)) { New-Item -ItemType Directory -Path $Path | Out-Null }
}

$repoRoot = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot "..\\..\\..")).Path
Set-Location $repoRoot

$buildAbs = (Join-Path $repoRoot $BuildDir)
$bench = Join-Path $buildAbs "tests\\perf\\bench_core_ops.exe"
if (-not (Test-Path -LiteralPath $bench)) {
  throw "bench_core_ops.exe not found. Build it first: cmake --build $BuildDir --target bench_core_ops"
}

$tmpOut = Join-Path $repoRoot "tests\\perf\\certification_output\\Perf_Summary.calibration.csv"
Ensure-Dir (Split-Path -Parent $tmpOut)

# To avoid flaky gates, we calibrate using the max p95/p99 across multiple runs, then apply headroom.
$maxByOp = @{}
if ($Repeats -lt 1) { $Repeats = 1 }

for ($i = 1; $i -le $Repeats; $i++) {
  & $bench --out $tmpOut --iters $Iters | Out-Null

  if (-not (Test-Path -LiteralPath $tmpOut)) {
    throw "bench did not emit: $tmpOut"
  }

  $rows = Import-Csv -LiteralPath $tmpOut
  if (-not $rows -or $rows.Count -lt 1) {
    throw "calibration output CSV is empty: $tmpOut"
  }

  foreach ($r in $rows) {
    $op = $r.op
    $p95 = [double]$r.p95_us
    $p99 = [double]$r.p99_us

    if (-not $maxByOp.ContainsKey($op)) {
      $maxByOp[$op] = [pscustomobject]@{ p95 = $p95; p99 = $p99 }
      continue
    }

    if ($p95 -gt $maxByOp[$op].p95) { $maxByOp[$op].p95 = $p95 }
    if ($p99 -gt $maxByOp[$op].p99) { $maxByOp[$op].p99 = $p99 }
  }

  if ($PauseMs -gt 0) { Start-Sleep -Milliseconds $PauseMs }
}

$outAbs = Join-Path $repoRoot $OutCsv
Ensure-Dir (Split-Path -Parent $outAbs)

"op,p95_us,p99_us" | Set-Content -LiteralPath $outAbs -Encoding ASCII
foreach ($k in $maxByOp.Keys) {
  $op = $k
  $p95 = [double]$maxByOp[$k].p95
  $p99 = [double]$maxByOp[$k].p99

  $p95Bud = [math]::Ceiling($p95 * $HeadroomP95)
  $p99Bud = [math]::Ceiling($p99 * $HeadroomP99)

  "$op,$p95Bud,$p99Bud" | Add-Content -LiteralPath $outAbs -Encoding ASCII
}

Write-Host ("Calibrated thresholds written to: " + $outAbs)
Write-Host ("To enforce them: cmake -S . -B " + $BuildDir + " -DSHM_PERF_THRESHOLDS_CSV=`"" + $outAbs + "`"")
