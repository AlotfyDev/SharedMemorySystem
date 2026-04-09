$ErrorActionPreference = "Stop"

$repoRoot = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot "..")).Path
Set-Location $repoRoot

$src = Join-Path $repoRoot "src/interop/thin_c_abi/include"
$dst = Join-Path $repoRoot "artifacts/include/thin_c_abi"

if (-not (Test-Path -LiteralPath $src)) {
  throw "Thin ABI include directory not found: $src"
}

New-Item -ItemType Directory -Force -Path $dst | Out-Null

# Copy the whole header set (including forwarding headers under include/thin_c_abi/*).
Copy-Item -Recurse -Force -Path (Join-Path $src "*") -Destination $dst

Write-Host ("Exported Thin C ABI headers to: " + $dst)
