$ErrorActionPreference = 'Stop'

$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$python = (Get-Command python -ErrorAction Stop).Source
$node = (Get-Command node -ErrorAction Stop).Source
$checker = Join-Path $repoRoot 'tools\codex-skills\castleguard-project-management\scripts\check_project_state.py'
$configEditor = Join-Path $repoRoot 'tools\config-editor'

function Assert-CommandSucceeded {
    param([Parameter(Mandatory)][string]$Name)
    if ($LASTEXITCODE -ne 0) {
        throw "$Name failed with exit code $LASTEXITCODE."
    }
}

Push-Location $repoRoot
try {
    Write-Host '1/4 Checking canonical project state...'
    & $python $checker
    Assert-CommandSucceeded 'Project-state check'

    Write-Host '2/4 Configuring, building, and testing the Windows game...'
    & (Join-Path $PSScriptRoot 'build-windows.ps1') -Action all

    Write-Host '3/4 Running configuration service tests...'
    & $python -m unittest discover -s $configEditor -p 'test_*.py'
    Assert-CommandSucceeded 'Python tests'

    Write-Host '4/4 Running configuration browser tests...'
    $javascriptTests = Get-ChildItem $configEditor -Filter 'test_*.cjs' -File | Sort-Object Name
    & $node --test @($javascriptTests.FullName)
    Assert-CommandSucceeded 'JavaScript tests'

    Write-Host 'CastleGuard Windows verification passed.'
}
finally {
    Pop-Location
}
