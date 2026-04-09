param(
  [string]$ArtifactsDir = "ci/artifacts/latest"
)

$ErrorActionPreference = "Stop"

function Ensure-Dir([string]$Path) {
  if (-not (Test-Path -LiteralPath $Path)) { New-Item -ItemType Directory -Path $Path | Out-Null }
}

function Require-File([string]$Path) {
  if (-not (Test-Path -LiteralPath $Path)) { throw "Missing required file: $Path" }
}

function Require-Dir([string]$Path) {
  if (-not (Test-Path -LiteralPath $Path)) { throw "Missing required directory: $Path" }
}

function Read-OverallStatus([string]$SummaryCsv) {
  Require-File $SummaryCsv
  $row = (Import-Csv -LiteralPath $SummaryCsv | Select-Object -First 1)
  if (-not $row) { throw "Empty summary CSV: $SummaryCsv" }
  if ($row.overall_status -ne "pass") {
    throw ("Gate summary failed: " + $SummaryCsv + " overall_status=" + $row.overall_status)
  }
}

$repoRoot = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot "..")).Path
$artAbs = (Resolve-Path -LiteralPath (Join-Path $repoRoot $ArtifactsDir) -ErrorAction SilentlyContinue)?.Path
if (-not $artAbs) { $artAbs = (Join-Path $repoRoot $ArtifactsDir) }

Require-Dir $artAbs

# Required artifact layout.
Require-Dir (Join-Path $artAbs "bin")
Require-Dir (Join-Path $artAbs "include")
Require-Dir (Join-Path $artAbs "gtest")
Require-Dir (Join-Path $artAbs "ffi")
Require-Dir (Join-Path $artAbs "perf")
Require-Dir (Join-Path $artAbs "durability")

Require-File (Join-Path $artAbs "bin\\thin_c_abi.dll")
Require-Dir (Join-Path $artAbs "include\\thin_c_abi")

Read-OverallStatus (Join-Path $artAbs "gtest\\GTest_CTest_Summary.csv")
Read-OverallStatus (Join-Path $artAbs "ffi\\Python_Runtime_Summary.csv")
Read-OverallStatus (Join-Path $artAbs "ffi\\CSharp_Runtime_Summary.csv")

Require-File (Join-Path $artAbs "perf\\Perf_Summary.csv")
Require-File (Join-Path $artAbs "perf\\StressMem_Summary.csv")
Require-File (Join-Path $artAbs "durability\\Durability_Summary_DUR_001.csv")
Require-File (Join-Path $artAbs "durability\\Durability_Summary_DUR_005.csv")

# Generate a deterministic manifest (hashes) for reproducibility verification.
$manifestDir = Join-Path $artAbs "manifest"
Ensure-Dir $manifestDir

$manifestCsv = Join-Path $manifestDir "Manifest_SHA256.csv"
"relative_path,sha256,length_bytes,last_write_utc" | Set-Content -LiteralPath $manifestCsv -Encoding ASCII

$files = Get-ChildItem -LiteralPath $artAbs -File -Recurse | Sort-Object FullName
foreach ($f in $files) {
  $rel = $f.FullName.Substring($artAbs.Length).TrimStart('\','/')
  $h = (Get-FileHash -LiteralPath $f.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
  $len = $f.Length
  $ts = $f.LastWriteTimeUtc.ToString("yyyy-MM-ddTHH:mm:ssZ")
  "$rel,$h,$len,$ts" | Add-Content -LiteralPath $manifestCsv -Encoding ASCII
}

# Record tool versions for debugging reproducibility regressions.
$envCsv = Join-Path $manifestDir "Build_Environment.csv"
"key,value" | Set-Content -LiteralPath $envCsv -Encoding ASCII
function Add-KV([string]$k, [string]$v) {
  $clean = ($v -replace "[\r\n]+", " ")
  ($k + "," + $clean) | Add-Content -LiteralPath $envCsv -Encoding ASCII
}

Add-KV "generated_utc" ((Get-Date).ToUniversalTime().ToString("yyyy-MM-ddTHH:mm:ssZ"))
Add-KV "cmake" ((cmake --version | Select-Object -First 1) -join " ")
Add-KV "ninja" ((ninja --version) -join " ")
Add-KV "python" ((python --version) -join " ")
Add-KV "dotnet" ((dotnet --version) -join " ")

Write-Host ("Verified artifacts + wrote manifest: " + $manifestCsv)
