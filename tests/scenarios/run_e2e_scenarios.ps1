param(
    [string]$BuildDir = "build",
    [string]$OutDir = "certification_output"
)

$ErrorActionPreference = "Stop"

$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path

# Define all test suites
$testSuites = @(
    @{ Name = "Extensions"; Dir = "extensions"; Runner = "run_extensions_scenarios.ps1" },
    @{ Name = "Core Functionality"; Dir = "core_functionality"; Runner = "run_core_functionality_scenarios.ps1" },
    @{ Name = "Query Operations"; Dir = "query_operations"; Runner = "run_query_operations_scenarios.ps1" },
    @{ Name = "Lifecycle Management"; Dir = "lifecycle_management"; Runner = "run_lifecycle_management_scenarios.ps1" },
    @{ Name = "Configuration Variations"; Dir = "configuration_variations"; Runner = "run_configuration_variations_scenarios.ps1" },
    @{ Name = "Boundary Conditions"; Dir = "boundary_conditions"; Runner = "run_boundary_conditions_scenarios.ps1" },
    @{ Name = "Performance Monitoring"; Dir = "performance_monitoring"; Runner = "run_performance_monitoring_scenarios.ps1" }
)

# Run each test suite
foreach ($suite in $testSuites) {
    Write-Host "Running $($suite.Name) test suite..." -ForegroundColor Green

    $suiteDir = Join-Path $scriptDir $suite.Dir
    $runner = Join-Path $suiteDir $suite.Runner

    if (!(Test-Path $runner)) {
        Write-Warning "Test suite runner not found: $runner"
        continue
    }

    try {
        & $runner -BuildDir $BuildDir -OutDir $OutDir
        Write-Host "$($suite.Name) test suite completed successfully." -ForegroundColor Green
    }
    catch {
        Write-Error "$($suite.Name) test suite failed: $($_.Exception.Message)"
        throw
    }
}

Write-Host "All E2E test suites completed." -ForegroundColor Green