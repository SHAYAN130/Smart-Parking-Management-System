param(
    [switch]$Desktop
)

$ErrorActionPreference = "Stop"
$projectRoot = Split-Path -Parent $PSScriptRoot
$qtRoot = if ($env:QT_ROOT) { $env:QT_ROOT } else { "C:\Qt\6.10.3\mingw_64" }
$mingwRoot = if ($env:QT_MINGW_ROOT) { $env:QT_MINGW_ROOT } else { "C:\Qt\Tools\mingw1310_64" }
$env:Path = "$(Join-Path $mingwRoot 'bin');$(Join-Path $qtRoot 'bin');$env:Path"
$application = Join-Path $projectRoot "build\qt\smart_parking.exe"
if ($Desktop) {
    & $application "--desktop"
}
else {
    & $application
}
