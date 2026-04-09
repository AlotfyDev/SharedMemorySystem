param(
  # Script lives at: tests/gtest/tools. Stable root is 3 levels up.
  [string]$StableRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\..\..")).Path,
  [string]$BuildDir = "",
  [string]$OutDir = ""
)

$ErrorActionPreference = "Stop"

function Invoke-Native([string]$File, [object[]]$ArgList) {
  & $File @ArgList
  if ($LASTEXITCODE -ne 0) {
    throw ("Command failed (" + $LASTEXITCODE + "): " + $File + " " + ($ArgList -join " "))
  }
}

if ([string]::IsNullOrWhiteSpace($BuildDir)) {
  $BuildDir = Join-Path $StableRoot "tmp_validation\build_gtest"
}
if ([string]::IsNullOrWhiteSpace($OutDir)) {
  $OutDir = Join-Path $StableRoot "tests\gtest\certification_output"
}

New-Item -ItemType Directory -Force -Path $OutDir | Out-Null

function To-IdFromGTestSuite([string]$suiteName) {
  # GTest suite names are like: UT_SEG_001, IT_INT_010, CT_ABI_007
  if ($suiteName -match '^(UT|IT|CT|H|S|PERF|STRESS|DUR|ABI)_([A-Z0-9]+)_([0-9]{3})$') {
    return "$($Matches[1])-$($Matches[2])-$($Matches[3])"
  }
  # Non-gtest CTest tests can be named as: DUR_001, PERF_001, STRESS_001, ABI_001
  if ($suiteName -match '^(DUR|PERF|STRESS|ABI)_([0-9]{3})$') {
    return "$($Matches[1])-$($Matches[2])"
  }
  return ""
}

function Shorten([string]$s, [int]$maxLen) {
  if ($null -eq $s) { return "" }
  if ($s.Length -le $maxLen) { return $s }
  return $s.Substring(0, $maxLen)
}

$generatedUtc = (Get-Date).ToUniversalTime().ToString("yyyy-MM-ddTHH:mm:ssZ")
$runId = (Get-Date).ToUniversalTime().ToString("yyyyMMddTHHmmssZ")

$junitPath = Join-Path $OutDir ("GTest_CTest_JUnit_" + $runId + ".xml")
$certCsv = Join-Path $OutDir "GTest_CTest_Certification.csv"
$summaryCsv = Join-Path $OutDir "GTest_CTest_Summary.csv"

Write-Host ("StableRoot: " + $StableRoot)
Write-Host ("BuildDir:   " + $BuildDir)
Write-Host ("OutDir:     " + $OutDir)

if (-not (Test-Path (Join-Path $StableRoot "CMakeLists.txt"))) {
  throw "StableRoot does not look like a CMake project root (missing CMakeLists.txt): $StableRoot"
}

Push-Location $StableRoot
try {
  # Make sure the build dir exists and is up-to-date.
  Invoke-Native "cmake" @("-S",".","-B",$BuildDir,"-DSHM_ENABLE_TESTING=ON")
  Invoke-Native "cmake" @("--build",$BuildDir,"-j","8")
} finally {
  Pop-Location
}

Push-Location $BuildDir
try {
  # Use CTest's JUnit output for deterministic machine parsing.
  # Note: --output-on-failure prints to console; JUnit is the source of truth for CSV.
  & ctest --output-on-failure --output-junit $junitPath
  $ctestExit = $LASTEXITCODE
} finally {
  Pop-Location
}

if (-not (Test-Path $junitPath)) {
  throw "Expected JUnit output not found at: $junitPath"
}

[xml]$xml = Get-Content -Raw $junitPath

$rows = @()

# Support both <testsuites><testsuite>... and flat <testsuite> roots.
$testSuites = @()
if ($xml.testsuites -and $xml.testsuites.testsuite) { $testSuites = @($xml.testsuites.testsuite) }
elseif ($xml.testsuite) { $testSuites = @($xml.testsuite) }

foreach ($ts in $testSuites) {
  $suiteName = [string]$ts.name
  $testcases = @()
  if ($ts.testcase) { $testcases = @($ts.testcase) }

  foreach ($tc in $testcases) {
    $caseName = [string]$tc.name

    # CTest's JUnit writer may put the full GTest name into testcase.name and keep testsuite.name empty.
    # Normalize to: suite = "UT_SEG_001", case = "FooBar" so planned_test_id can be derived.
    if ([string]::IsNullOrWhiteSpace($suiteName) -and -not [string]::IsNullOrWhiteSpace($caseName)) {
      $dot = $caseName.IndexOf(".")
      if ($dot -gt 0) {
        $suiteName = $caseName.Substring(0, $dot)
        $caseName = $caseName.Substring($dot + 1)
      }
    }
    $timeSec = 0.0
    if ($tc.time) { [double]::TryParse([string]$tc.time, [ref]$timeSec) | Out-Null }

    $failed = $false
    $skipped = $false
    $failureMsg = ""

    if ($tc.failure) {
      $failed = $true
      $failureMsg = Shorten(([string]$tc.failure.InnerText), 500)
      if ([string]::IsNullOrWhiteSpace($failureMsg) -and $tc.failure.message) {
        $failureMsg = Shorten(([string]$tc.failure.message), 500)
      }
    }
    if ($tc.skipped) {
      $skipped = $true
    }

    $status = "pass"
    if ($skipped) { $status = "skip" }
    if ($failed) { $status = "fail" }

    $plannedId = To-IdFromGTestSuite $suiteName
    if ([string]::IsNullOrWhiteSpace($plannedId)) {
      $plannedId = To-IdFromGTestSuite ($caseName.Split(".")[0])
    }

    $fullName = $suiteName
    if (-not [string]::IsNullOrWhiteSpace($caseName)) { $fullName = $suiteName + "." + $caseName }

    $rows += [pscustomobject]@{
      generated_utc = $generatedUtc
      run_id = $runId
      planned_test_id = $plannedId
      gtest_suite = $suiteName
      gtest_case = $caseName
      test_name = $fullName
      status = $status
      duration_s = ("{0:N6}" -f $timeSec)
      failure_message = $failureMsg
    }
  }
}

$total = $rows.Count
$pass = ($rows | Where-Object { $_.status -eq "pass" }).Count
$fail = ($rows | Where-Object { $_.status -eq "fail" }).Count
$skip = ($rows | Where-Object { $_.status -eq "skip" }).Count

$overall = "pass"
if ($fail -gt 0 -or $ctestExit -ne 0) { $overall = "fail" }

$rows | Sort-Object planned_test_id, test_name | Export-Csv -NoTypeInformation -Encoding UTF8 $certCsv

[pscustomobject]@{
  generated_utc = $generatedUtc
  run_id = $runId
  total = $total
  pass = $pass
  fail = $fail
  skip = $skip
  overall_status = $overall
  ctest_exit_code = $ctestExit
  junit_xml = $junitPath
} | Export-Csv -NoTypeInformation -Encoding UTF8 $summaryCsv

Write-Host ("Wrote: " + $certCsv)
Write-Host ("Wrote: " + $summaryCsv)

exit $ctestExit
