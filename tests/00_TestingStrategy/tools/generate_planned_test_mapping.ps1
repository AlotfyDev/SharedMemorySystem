param(
    # Script location: tests/00_TestingStrategy/tools => stable root is 3 levels up.
    [string]$StableRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\\..\\..")).Path,
    [string]$PlannedCsv = "",
    [string]$OutCsv = ""
)

$ErrorActionPreference = "Stop"

if ([string]::IsNullOrWhiteSpace($PlannedCsv)) {
    $PlannedCsv = Join-Path $StableRoot "tests\\00_TestingStrategy\\SharedMemorySystem_Component_Internals_Test_Categories.csv"
}
if ([string]::IsNullOrWhiteSpace($OutCsv)) {
    $OutCsv = Join-Path $StableRoot "tests\\00_TestingStrategy\\SharedMemorySystem_PlannedTests_To_ExistingTests_Mapping.csv"
}

if (!(Test-Path $PlannedCsv)) {
    throw "Planned CSV not found: $PlannedCsv"
}

function Split-PlannedTests([string]$s) {
    if ([string]::IsNullOrWhiteSpace($s)) { return @() }
    # planned_tests uses '|' as a delimiter inside the CSV cell.
    return ($s -split '\|' | ForEach-Object { $_.Trim() } | Where-Object { $_ -ne "" })
}

function Is-PlannedId([string]$id) {
    return ($id -match "^(UT|IT)-[A-Z]+-[0-9]{3}$")
}

function Join-List([string[]]$items) {
    if ($null -eq $items -or $items.Count -eq 0) { return "" }
    return ($items | Select-Object -Unique) -join ";"
}

function Evidence-Strength([string[]]$hits) {
    if ($null -eq $hits -or $hits.Count -eq 0) { return "none" }
    foreach ($h in $hits) {
        # Strong evidence if the planned id appears explicitly ("id" reason), or the target file matches.
        if ($h -match "\(.*\bid\b.*\)" -or $h -match "target_base" -or $h -match "target_path") {
            return "strong"
        }
    }
    return "weak"
}

$plannedRows = Import-Csv -Path $PlannedCsv

function Is-IgnoredPath([string]$path) {
    # Exclude build outputs and other generated folders.
    return ($path -match "\\\\build\\\\") -or ($path -match "\\\\CMakeFiles\\\\") -or ($path -match "\\\\certification_output\\\\")
}

$codeExts = @(".c", ".cpp", ".h", ".hpp", ".cs", ".py", ".ps1")
$docExts  = @(".md", ".txt", ".mmd", ".csv", ".json")

function Collect-ScanFiles([string[]]$roots) {
    $files = New-Object System.Collections.Generic.List[object]
    foreach ($root in $roots) {
        if (!(Test-Path $root)) { continue }
        foreach ($f in (Get-ChildItem -Path $root -Recurse -File -ErrorAction SilentlyContinue)) {
            if (Is-IgnoredPath $f.FullName) { continue }
            $ext = $f.Extension.ToLowerInvariant()
            if ($codeExts -contains $ext -or $docExts -contains $ext) {
                $files.Add($f)
            }
        }
    }
    return $files.ToArray()
}

# Primary scan scope requested by user:
$primaryRoots = @(
    (Join-Path $StableRoot "tests\\unit"),
    (Join-Path $StableRoot "tests\\00.06.01_IPC_Physical_Core"),
    (Join-Path $StableRoot "tests\\00.06.02_Segmentor"),
    (Join-Path $StableRoot "tests\\00.06.04_SystemActor"),
    (Join-Path $StableRoot "tests\\00.06.05_Thin_C_ABI"),
    (Join-Path $StableRoot "tests\\00.06.06_Bindings")
)

# Optional: scenario harness evidence (not part of the requested scope, but useful signal).
$scenarioRoots = @(
    (Join-Path $StableRoot "tests\\scenarios")
)

$primaryFiles = Collect-ScanFiles $primaryRoots
$scenarioFiles = Collect-ScanFiles $scenarioRoots

function Find-Evidence(
    [string]$plannedId,
    [string]$component,
    [string]$targetFile,
    [object[]]$files
) {
    $targetBase = ""
    if (![string]::IsNullOrWhiteSpace($targetFile)) {
        $targetBase = [IO.Path]::GetFileName($targetFile)
    }

    $code = New-Object System.Collections.Generic.List[string]
    $doc = New-Object System.Collections.Generic.List[string]
    $scenario = New-Object System.Collections.Generic.List[string]

    foreach ($f in $files) {
        $path = $f.FullName
        $ext = $f.Extension.ToLowerInvariant()

        # Very small project => simple string scan is OK.
        $content = ""
        try { $content = Get-Content -Path $path -Raw -ErrorAction Stop } catch { continue }

        $hit = $false
        $why = @()

        if ($content -match [Regex]::Escape($plannedId)) { $hit = $true; $why += "id" }
        if (!$hit -and $component -and ($content -match [Regex]::Escape($component))) { $hit = $true; $why += "component" }
        if (!$hit -and $targetBase -and ($content -match [Regex]::Escape($targetBase))) { $hit = $true; $why += "target_base" }
        if (!$hit -and $targetFile -and ($content -match [Regex]::Escape($targetFile))) { $hit = $true; $why += "target_path" }

        if (-not $hit) { continue }

        $bucket = "code"
        if ($docExts -contains $ext) { $bucket = "doc" }

        $entry = "$path (" + ($why -join "+") + ")"
        if ($bucket -eq "doc") { $doc.Add($entry) } else { $code.Add($entry) }
    }

    return @{
        code = $code.ToArray()
        doc = $doc.ToArray()
    }
}

$out = New-Object System.Collections.Generic.List[object]

foreach ($row in $plannedRows) {
    $plannedIds = Split-PlannedTests $row.planned_tests | Where-Object { Is-PlannedId $_ }
    foreach ($plannedId in $plannedIds) {
        $ePrimary = Find-Evidence -plannedId $plannedId -component $row.component -targetFile $row.target_file -files $primaryFiles
        $eScenario = Find-Evidence -plannedId $plannedId -component $row.component -targetFile $row.target_file -files $scenarioFiles

        $primaryCodeHits = $ePrimary.code
        $primaryDocHits = $ePrimary.doc
        $scenarioCodeHits = $eScenario.code
        $scenarioDocHits = $eScenario.doc

        $primaryEvidenceType = "none"
        if ($primaryDocHits.Count -gt 0) { $primaryEvidenceType = "doc" }
        if ($primaryCodeHits.Count -gt 0) { $primaryEvidenceType = ($primaryEvidenceType -eq "none") ? "code" : ($primaryEvidenceType + "+code") }

        $scenarioEvidenceType = "none"
        if ($scenarioDocHits.Count -gt 0) { $scenarioEvidenceType = "doc" }
        if ($scenarioCodeHits.Count -gt 0) { $scenarioEvidenceType = ($scenarioEvidenceType -eq "none") ? "code" : ($scenarioEvidenceType + "+code") }

        $primaryCodeStrength = Evidence-Strength $primaryCodeHits
        $primaryDocStrength = Evidence-Strength $primaryDocHits
        $scenarioCodeStrength = Evidence-Strength $scenarioCodeHits
        $scenarioDocStrength = Evidence-Strength $scenarioDocHits

        $status = "planned_only"
        if ($primaryCodeHits.Count -gt 0) { $status = "has_primary_code_" + $primaryCodeStrength }
        elseif ($primaryDocHits.Count -gt 0) { $status = "has_primary_doc_" + $primaryDocStrength }
        elseif ($scenarioCodeHits.Count -gt 0) { $status = "has_scenario_code_" + $scenarioCodeStrength }
        elseif ($scenarioDocHits.Count -gt 0) { $status = "has_scenario_doc_" + $scenarioDocStrength }

        $out.Add([pscustomobject]@{
            planned_test_id = $plannedId
            component = $row.component
            category = $row.category
            intended_layer = $row.intended_layer
            target_file = $row.target_file
            primary_evidence_type = $primaryEvidenceType
            primary_evidence_code = Join-List $primaryCodeHits
            primary_evidence_docs = Join-List $primaryDocHits
            primary_code_strength = $primaryCodeStrength
            primary_doc_strength = $primaryDocStrength
            scenario_evidence_type = $scenarioEvidenceType
            scenario_evidence_code = Join-List $scenarioCodeHits
            scenario_evidence_docs = Join-List $scenarioDocHits
            scenario_code_strength = $scenarioCodeStrength
            scenario_doc_strength = $scenarioDocStrength
            status = $status
        })
    }
}

$out | Sort-Object component, planned_test_id | Export-Csv -Path $OutCsv -NoTypeInformation -Encoding UTF8
Write-Host "Wrote: $OutCsv"
