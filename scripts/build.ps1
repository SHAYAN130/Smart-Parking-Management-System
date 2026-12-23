param(
    [switch]$Tests,
    [switch]$Release
)

$ErrorActionPreference = "Stop"
$projectRoot = Split-Path -Parent $PSScriptRoot
$qtRoot = if ($env:QT_ROOT) { $env:QT_ROOT } else { "C:\Qt\6.10.3\mingw_64" }
$mingwRoot = if ($env:QT_MINGW_ROOT) { $env:QT_MINGW_ROOT } else { "C:\Qt\Tools\mingw1310_64" }
$cmake = "C:\Program Files\CMake\bin\cmake.exe"

foreach ($required in @(
        (Join-Path $qtRoot "lib\cmake\Qt6\Qt6Config.cmake"),
        (Join-Path $mingwRoot "bin\g++.exe"),
        $cmake
    )) {
    if (-not (Test-Path $required)) {
        throw "Required build tool was not found: $required"
    }
}

$env:Path = "$(Join-Path $mingwRoot 'bin');$(Join-Path $qtRoot 'bin');C:\Program Files\CMake\bin;$env:Path"
$buildDirectory = Join-Path $projectRoot "build\qt"
$configuration = if ($Release) { "Release" } else { "Debug" }

& $cmake -S $projectRoot -B $buildDirectory -G "MinGW Makefiles" `
    "-DCMAKE_PREFIX_PATH=$qtRoot" `
    "-DCMAKE_C_COMPILER=$(Join-Path $mingwRoot 'bin\gcc.exe')" `
    "-DCMAKE_CXX_COMPILER=$(Join-Path $mingwRoot 'bin\g++.exe')" `
    "-DBUILD_TESTING=ON" `
    "-DCMAKE_BUILD_TYPE=$configuration"
if ($LASTEXITCODE -ne 0) {
    throw "CMake configure failed with exit code $LASTEXITCODE"
}

& $cmake --build $buildDirectory --parallel
if ($LASTEXITCODE -ne 0) {
    throw "Build failed with exit code $LASTEXITCODE"
}

if ($Tests) {
    & ctest --test-dir $buildDirectory --output-on-failure
    if ($LASTEXITCODE -ne 0) {
        throw "CTest failed with exit code $LASTEXITCODE"
    }
}

if ($Release) {
    $releaseDirectory = Join-Path $projectRoot "dist\SmartParking"
    New-Item -ItemType Directory -Force -Path $releaseDirectory | Out-Null
    Copy-Item (Join-Path $buildDirectory "smart_parking.exe") $releaseDirectory -Force
    $deployTool = Join-Path $qtRoot "bin\windeployqt.exe"
    & $deployTool --release --compiler-runtime --dir $releaseDirectory `
        (Join-Path $releaseDirectory "smart_parking.exe")
    if ($LASTEXITCODE -ne 0) {
        throw "windeployqt failed with exit code $LASTEXITCODE"
    }
    $sqlitePlugin = Join-Path $releaseDirectory "sqldrivers\qsqlite.dll"
    if (-not (Test-Path $sqlitePlugin)) {
        throw "The deployed Qt SQLite driver was not found: $sqlitePlugin"
    }
    Get-ChildItem (Join-Path $releaseDirectory "sqldrivers") -Filter "*.dll" |
        Where-Object { $_.Name -ne "qsqlite.dll" } |
        Remove-Item -Force
    Copy-Item (Join-Path $projectRoot "README.md") $releaseDirectory -Force
    Copy-Item (Join-Path $projectRoot "docs\USER_MANUAL.md") $releaseDirectory -Force
    Write-Host "Release package created at dist\SmartParking"
}
