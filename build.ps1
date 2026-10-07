<#
.SYNOPSIS
    Builds the WaterSim project using CMake on Windows.
.PARAMETER Config
    Configuration type: 'Debug' (default) or 'Release'.
.PARAMETER Clean
    If set, cleans build directory before building.
.EXAMPLE
    .\build.ps1
    .\build.ps1 -Config Release
    .\build.ps1 -Clean
#>
param(
    [ValidateSet("Debug", "Release")]
    [string]$Config = "Debug",
    [switch]$Clean
)

$ErrorActionPreference = "Stop"
$ProjectRoot = $PSScriptRoot
Set-Location $ProjectRoot

Write-Host "========================================" -ForegroundColor Cyan
Write-Host " WaterSim Build Script (PowerShell)" -ForegroundColor Cyan
Write-Host " Configuration: $Config" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan

if ($Clean -and (Test-Path "build")) {
    Write-Host "[1/3] Cleaning build folder..." -ForegroundColor Yellow
    Remove-Item -Recurse -Force "build"
}

if (-not (Test-Path "build\CMakeCache.txt")) {
    Write-Host "[1/2] Configuring CMake..." -ForegroundColor Green
    cmake -S . -B build
    if ($LASTEXITCODE -ne 0) {
        Write-Error "CMake configuration failed."
        exit $LASTEXITCODE
    }
}

Write-Host "[2/2] Compiling ($Config)..." -ForegroundColor Green
cmake --build build --config $Config -j

if ($LASTEXITCODE -eq 0) {
    Write-Host "`nBuild succeeded successfully!" -ForegroundColor Green
    Write-Host "Executable location: .\build\$Config\WaterSim.exe" -ForegroundColor Gray
} else {
    Write-Error "Build failed with exit code $LASTEXITCODE"
    exit $LASTEXITCODE
}
