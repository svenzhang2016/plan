$ErrorActionPreference = "Stop"

$qtRoot = "D:\Qt6\6.8.0\msvc2022_64"
$windeployqt = "$qtRoot\bin\windeployqt.exe"
$exePath = "F:\plan\build\Debug\PlanClient.exe"
$qmlDir = "F:\plan\client"
$exeDir = Split-Path -Parent $exePath

if (!(Test-Path $windeployqt)) {
    Write-Error "windeployqt not found: $windeployqt"
    exit 1
}

if (!(Test-Path $exePath)) {
    Write-Error "Executable not found: $exePath"
    exit 1
}

Write-Host "Deploying Qt runtime..."
& $windeployqt --qmldir $qmlDir $exePath

$qtConfPath = Join-Path $exeDir "qt.conf"
@"
[Paths]
Plugins=plugins
Qml2Imports=qml
"@ | Set-Content -Path $qtConfPath -Encoding ASCII

Write-Host "Deployment complete."
