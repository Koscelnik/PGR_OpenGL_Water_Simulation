<#
.SYNOPSIS
    Builds the Debug target and provides debug launching for WaterSim.
#>
param(
    [switch]$NoBuild
)

$ErrorActionPreference = "Stop"
$ProjectRoot = $PSScriptRoot
Set-Location $ProjectRoot

if (-not $NoBuild) {
    & "$ProjectRoot\build.ps1" -Config Debug
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }
}

$ExePath = "$ProjectRoot\build\Debug\WaterSim.exe"
if (-not (Test-Path $ExePath)) {
    $ExePath = "$ProjectRoot\build\WaterSim.exe"
}

Write-Host "========================================" -ForegroundColor Magenta
Write-Host " Debugging WaterSim" -ForegroundColor Magenta
Write-Host " Target: $ExePath" -ForegroundColor Magenta
Write-Host "========================================" -ForegroundColor Magenta
Write-Host "Tip: To debug with breakpoints and step-through:" -ForegroundColor Yellow
Write-Host "  1. In VS Code: Press F5 (select 'Debug WaterSim (MSVC)')" -ForegroundColor Gray
Write-Host "  2. In Visual Studio: Open build\WaterSim.sln and press F5" -ForegroundColor Gray
Write-Host "Launching debug executable now..." -ForegroundColor Cyan

Push-Location (Split-Path $ExePath)
try {
    & $ExePath
} finally {
    Pop-Location
}
