$ErrorActionPreference = "Stop"

$projectRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $projectRoot

$compiler = "$env:LOCALAPPDATA\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\mingw64\bin\g++.exe"
if (-not (Test-Path $compiler)) {
    throw "MinGW compiler not found at $compiler"
}

New-Item -ItemType Directory -Force -Path build,dist | Out-Null

& $compiler -std=c++17 -Wall -Wextra -Wpedantic -Iinclude `
    src/main.cpp src/ParkingSystem.cpp `
    -o dist/smart_parking.exe

& $compiler -std=c++17 -Wall -Wextra -Wpedantic -Iinclude `
    tests/test_parking.cpp src/ParkingSystem.cpp `
    -o build/test_parking.exe

Copy-Item README.md dist/README.md
Copy-Item .gitignore dist/.gitignore
Write-Host "Release executable: dist\smart_parking.exe"
