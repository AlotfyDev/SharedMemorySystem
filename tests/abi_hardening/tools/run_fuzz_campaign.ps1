param(
  [string]$ClangRoot = "D:/CppBridgeVSC/SharedMemory/Dependencies/clang+llvm-22.1.2-x86_64-pc-windows-msvc",
  [string]$BuildDir = "tmp_validation/build_fuzz_clangcl",
  [int]$Seconds = 600,
  [string]$CorpusDir = "tests/abi_hardening/corpus/thin_c_abi",
  [string]$DictPath = "tests/abi_hardening/corpus/thin_c_abi/recommended.dict",
  [string]$ArtifactsDir = "tests/abi_hardening/artifacts/latest",
  [string]$OutCsv = "tests/abi_hardening/certification_output/Fuzz_Summary.csv",
  [switch]$MinimizeCrashers = $true,
  [int]$MinimizeSeconds = 60
)

$ErrorActionPreference = "Stop"

function Ensure-Dir([string]$Path) {
  if (-not (Test-Path -LiteralPath $Path)) { New-Item -ItemType Directory -Force -Path $Path | Out-Null }
}

$repoRoot = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot "..\\..\\..")).Path
Set-Location $repoRoot

$clangCl = Join-Path $ClangRoot "bin\\clang-cl.exe"
if (-not (Test-Path -LiteralPath $clangCl)) { throw "clang-cl not found: $clangCl" }

# Clang runtime directory (needed to stage asan dynamic dll for clean runs).
$rtDir = Get-ChildItem -LiteralPath (Join-Path $ClangRoot "lib\\clang") -Directory | Sort-Object Name -Descending | Select-Object -First 1
if (-not $rtDir) { throw "clang lib\\clang/<ver> missing under: $ClangRoot" }
$clangRtWin = Join-Path $rtDir.FullName "lib\\windows"
if (-not (Test-Path -LiteralPath $clangRtWin)) { throw "clang runtime windows dir not found: $clangRtWin" }

# Enter VS dev env so clang-cl can find Windows SDK + MSVC libs.
$vswhere = "C:\\Program Files (x86)\\Microsoft Visual Studio\\Installer\\vswhere.exe"
if (-not (Test-Path -LiteralPath $vswhere)) { throw "vswhere not found: $vswhere" }

# Prefer a VS instance that actually provides stl_asan.lib (typically Community/Enterprise with C++ ASan installed),
# otherwise fall back to latest.
$instances = & $vswhere -products * -format json | ConvertFrom-Json
if (-not $instances) { throw "No VS instances found by vswhere" }

$pick = $null
foreach ($inst in $instances) {
  $root = $inst.installationPath
  $msvc = Join-Path $root "VC\\Tools\\MSVC"
  if (-not (Test-Path -LiteralPath $msvc)) { continue }
  $verDir = (Get-ChildItem -LiteralPath $msvc -Directory | Sort-Object Name -Descending | Select-Object -First 1).FullName
  if (-not $verDir) { continue }
  $stlAsan = Join-Path $verDir "lib\\x64\\stl_asan.lib"
  if (Test-Path -LiteralPath $stlAsan) { $pick = $root; break }
}

if (-not $pick) {
  $pick = (& $vswhere -latest -products * -property installationPath)
}
if (-not $pick) { throw "VS installation not found by vswhere" }

$vsDevCmd = Join-Path $pick "Common7\\Tools\\VsDevCmd.bat"
if (-not (Test-Path -LiteralPath $vsDevCmd)) { throw "VsDevCmd.bat not found: $vsDevCmd" }

# Compute MSVC lib/x64 dir + ASan dll path from chosen VS instance.
$msvcRoot = Join-Path $pick "VC\\Tools\\MSVC"
if (-not (Test-Path -LiteralPath $msvcRoot)) { throw "MSVC toolset not found under: $pick" }
$msvcVer = (Get-ChildItem -LiteralPath $msvcRoot -Directory | Sort-Object Name -Descending | Select-Object -First 1).FullName
if (-not $msvcVer) { throw "MSVC version dir not found under: $msvcRoot" }
$msvcLibX64 = Join-Path $msvcVer "lib\\x64"
$asanDllVs = Join-Path $msvcVer "bin\\Hostx64\\x64\\clang_rt.asan_dynamic-x86_64.dll"
if (-not (Test-Path -LiteralPath $asanDllVs)) {
  # Fallback path variant.
  $asanDllVs = Join-Path $msvcVer "bin\\Hostx86\\x64\\clang_rt.asan_dynamic-x86_64.dll"
}
if (-not (Test-Path -LiteralPath $msvcLibX64)) { throw "MSVC lib\\x64 not found: $msvcLibX64" }
if (-not (Test-Path -LiteralPath $asanDllVs)) { throw "ASan DLL not found under MSVC toolset: $msvcVer" }

Ensure-Dir $BuildDir
Ensure-Dir $CorpusDir
Ensure-Dir $ArtifactsDir
Ensure-Dir (Split-Path -Parent $OutCsv)

$buildAbs = (Resolve-Path -LiteralPath $BuildDir).Path
$corpusAbs = (Resolve-Path -LiteralPath $CorpusDir).Path
$artAbs = (Resolve-Path -LiteralPath $ArtifactsDir).Path
$outAbs = (Join-Path (Resolve-Path -LiteralPath (Split-Path -Parent $OutCsv)).Path (Split-Path -Leaf $OutCsv))
$dictAbs = $null
if ($DictPath) {
  $dictCandidate = $DictPath
  if (-not [System.IO.Path]::IsPathRooted($dictCandidate)) {
    $dictCandidate = Join-Path $repoRoot $dictCandidate
  }

  if (Test-Path -LiteralPath $dictCandidate) {
    $dictAbs = (Resolve-Path -LiteralPath $dictCandidate).Path
  }
}

$cfg = "cmake -S . -B `"$buildAbs`" -G `"NMake Makefiles`" " +
       "-DCMAKE_C_COMPILER=`"$clangCl`" " +
       "-DCMAKE_CXX_COMPILER=`"$clangCl`" " +
       "-DCMAKE_BUILD_TYPE=Release " +
       "-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDLL " +
       "-DSHM_ENABLE_TESTING=ON " +
       "-DSHM_ENABLE_FUZZING=ON " +
       "-DSHM_BUILD_THIN_C_ABI=ON " +
       "-DSHM_WARNINGS_AS_ERRORS=OFF " +
       "-DSHM_VS_MSCV_LIB_DIR=`"$msvcLibX64`" " +
       "-DSHM_VS_ASAN_DLL_PATH=`"$asanDllVs`""

$bld = "cmake --build `"$buildAbs`" --target shm_fuzz_thin_c_abi"

$fuzzExe = Join-Path $buildAbs "tests\\abi_fuzz\\shm_fuzz_thin_c_abi.exe"
$asanDll = $asanDllVs

$fuzzRun = @(
  "`"$fuzzExe`"",
  "`"$corpusAbs`"",
  $(if ($dictAbs) { "-dict=`"$dictAbs`"" } else { $null }),
  "-max_total_time=$Seconds",
  "-artifact_prefix=`"$artAbs\\`"",
  "-print_final_stats=1",
  "-timeout=5",
  "-max_len=4096"
) -join " "

# Run in a cmd session initialized with VsDevCmd.bat so link is stable.
$log = Join-Path $artAbs "fuzz_stdout.txt"
$cmdFile = Join-Path $artAbs "run_fuzz.cmd"
$cmdBody = @"
@echo off
call "$vsDevCmd" -arch=amd64 -host_arch=amd64
$cfg
$bld
if exist "$asanDll" copy /Y "$asanDll" "$([System.IO.Path]::GetDirectoryName($fuzzExe))" >NUL
$fuzzRun
"@
Set-Content -LiteralPath $cmdFile -Value $cmdBody -Encoding ASCII

$sw = [System.Diagnostics.Stopwatch]::StartNew()
cmd /c "`"$cmdFile`"" *>&1 | Tee-Object -FilePath $log | Out-Null
$sw.Stop()

$status = if ($LASTEXITCODE -eq 0) { "pass" } else { "fail" }

$minLog = Join-Path $artAbs "fuzz_minimize_log.txt"
$minCount = 0
if ($MinimizeCrashers -and $LASTEXITCODE -ne 0) {
  # Heuristic: libFuzzer writes crash artifacts to artifact_prefix directory.
  $artFiles = Get-ChildItem -LiteralPath $artAbs -File -ErrorAction SilentlyContinue | Where-Object {
    $_.Name -notin @('fuzz_stdout.txt','fuzz_minimize_log.txt')
  }

  if ($artFiles -and $artFiles.Count -gt 0) {
    "minimize_start_utc=$((Get-Date).ToUniversalTime().ToString('yyyy-MM-ddTHH:mm:ssZ'))" | Set-Content -LiteralPath $minLog -Encoding ASCII

    foreach ($af in $artFiles) {
      $stamp = (Get-Date).ToUniversalTime().ToString("yyyyMMddTHHmmssZ")
      $minOut = Join-Path $artAbs ("min_" + $stamp + "_" + $af.Name)
      $regOut = Join-Path $corpusAbs ("regress_" + $stamp + "_" + $af.Name)

      # Run minimization (bounded). If it fails, keep the original artifact as regression.
      $minCmd = @(
        "call `"$vsDevCmd`" -arch=amd64 -host_arch=amd64",
        "if exist `"$asanDll`" copy /Y `"$asanDll`" `"$([System.IO.Path]::GetDirectoryName($fuzzExe))`" >NUL",
        "`"$fuzzExe`" -minimize_crash=1 -max_total_time=$MinimizeSeconds -exact_artifact_path=`"$minOut`" `"$($af.FullName)`""
      ) -join "`r`n"

      cmd /c $minCmd *>&1 | Add-Content -LiteralPath $minLog -Encoding ASCII

      if (Test-Path -LiteralPath $minOut) {
        Copy-Item -Force -LiteralPath $minOut -Destination $regOut
        $minCount += 1
      } else {
        Copy-Item -Force -LiteralPath $af.FullName -Destination $regOut
      }
    }
  }
}

$gen = (Get-Date).ToUniversalTime().ToString("yyyy-MM-ddTHH:mm:ssZ")
"generated_utc,gate_id,status,toolchain,requested_seconds,elapsed_seconds,corpus_dir,artifact_dir,log_path" | Set-Content -LiteralPath $outAbs -Encoding ASCII
"$gen,PR-GATE-ABI-004,$status,clang-cl/libFuzzer,$Seconds,$([math]::Round($sw.Elapsed.TotalSeconds,3)),`"$corpusAbs`",`"$artAbs`",`"$log`"" | Add-Content -LiteralPath $outAbs -Encoding ASCII

Write-Host ("Fuzz summary: " + $outAbs)
exit $LASTEXITCODE
