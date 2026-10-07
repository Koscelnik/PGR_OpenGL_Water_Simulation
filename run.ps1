<#
.SYNOPSIS
    Builds (if necessary) and runs the WaterSim application on Windows.
.PARAMETER Config
    Configuration type: 'Debug' (default) or 'Release'.
.PARAMETER NoBuild
    If set, skips compilation and directly launches the existing executable.
.EXAMPLE
    .\run.ps1
    .\run.ps1 -Config Release
    .\run.ps1 -NoBuild
#>
param(
    [ValidateSet("Debug", "Release")]
    [string]$Config = "Debug",
    [switch]$NoBuild
)

$ErrorActionPreference = "Stop"
$ProjectRoot = $PSScriptRoot
Set-Location $ProjectRoot

if (-not $NoBuild) {
    & "$ProjectRoot\build.ps1" -Config $Config
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }
}

$ExePath = "$ProjectRoot\build\$Config\WaterSim.exe"
if (-not (Test-Path $ExePath)) {
    $ExePath = "$ProjectRoot\build\WaterSim.exe"
}

if (-not (Test-Path $ExePath)) {
    Write-Error "Executable not found at '$ExePath'. Please build the project first."
    exit 1
}

Write-Host "`nLaunching WaterSim ($Config)..." -ForegroundColor Cyan
Push-Location (Split-Path $ExePath)
try {
    & $ExePath
} finally {
    Pop-Location
}
