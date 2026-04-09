param(
  [string]$BuildDir = "tmp_validation/build_gtest",
  [string[]]$CMakeConfigureArgs = @(),
  [switch]$SkipBuild,
  [switch]$SkipCtest,
  [switch]$SkipPython,
  [switch]$SkipCSharp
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

function Copy-Mingw-RuntimeDepsIfNeeded([string]$buildDirAbs, [string]$artifactBinAbs) {
  $cache = Join-Path $buildDirAbs "CMakeCache.txt"
  if (-not (Test-Path -LiteralPath $cache)) { return }

  $compilerLine = (Select-String -LiteralPath $cache -Pattern "^CMAKE_CXX_COMPILER:FILEPATH=" -ErrorAction SilentlyContinue | Select-Object -First 1).Line
  if (-not $compilerLine) { return }

  $compiler = $compilerLine.Split("=", 2)[1]
  if ($compiler -notlike "*msys64*mingw64*") { return }

  $mingwBin = Split-Path -Parent $compiler
  $deps = @("libstdc++-6.dll", "libgcc_s_seh-1.dll", "libwinpthread-1.dll")

  foreach ($d in $deps) {
    $src = Join-Path $mingwBin $d
    if (Test-Path -LiteralPath $src) {
      Copy-Item -Force -LiteralPath $src -Destination $artifactBinAbs
    }
  }
}

$repoRoot = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot "..")).Path
Set-Location $repoRoot

Ensure-Dir (Join-Path $repoRoot "tools") | Out-Null

$buildDirAbs = (Resolve-Path -LiteralPath (Join-Path $repoRoot $BuildDir) -ErrorAction SilentlyContinue)?.Path
if (-not $buildDirAbs) {
  $buildDirAbs = (Join-Path $repoRoot $BuildDir)
  Ensure-Dir $buildDirAbs
}

if (-not $SkipBuild) {
  $cfgArgs = @("-S",".","-B",$buildDirAbs) + @($CMakeConfigureArgs)
  Invoke-Native "cmake" $cfgArgs
  Invoke-Native "cmake" @("--build",$buildDirAbs,"--target","thin_c_abi")
  Invoke-Native "cmake" @("--build",$buildDirAbs)
}

$artifactBinAbs = (Join-Path $repoRoot "artifacts/bin")
Ensure-Dir $artifactBinAbs
Copy-Mingw-RuntimeDepsIfNeeded $buildDirAbs $artifactBinAbs

if (-not $SkipCtest) {
  Invoke-Native "pwsh" @("-NoProfile","-ExecutionPolicy","Bypass","-File","tests/gtest/tools/run_ctest_certification.ps1","-BuildDir",$BuildDir)
}

if (-not $SkipPython) {
  Invoke-Native "python" @("-m","bindings.python_ffi.verify_runtime","--dll","artifacts/bin/thin_c_abi.dll")
}

if (-not $SkipCSharp) {
  Invoke-Native "dotnet" @("run","--project","bindings/csharp_ffi/RuntimeRunner/RuntimeRunner.csproj","--","--dll","artifacts/bin/thin_c_abi.dll")
}
