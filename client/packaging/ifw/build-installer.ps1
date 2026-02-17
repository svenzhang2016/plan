$ErrorActionPreference = "Stop"

$qtBin = "D:\Qt6\6.8.0\msvc2022_64\bin"
$ifwBin = "D:\Qt\Tools\QtInstallerFramework\4.6\bin"
$buildDir = "F:\plan\build\Release"
$projectDir = "F:\plan\client"
$payloadDir = Join-Path $projectDir "packaging\ifw\packages\com.plan.client\data"
$configDir = Join-Path $projectDir "packaging\ifw"

if (!(Test-Path $qtBin)) { throw "Qt bin not found: $qtBin" }
if (!(Test-Path $ifwBin)) { throw "IFW bin not found: $ifwBin" }
if (!(Test-Path $buildDir)) { throw "Build dir not found: $buildDir" }

Write-Host "Building app (Release)..."
cmake --build "F:\plan\build" --config Release

Write-Host "Deploying Qt runtime..."
& "$qtBin\windeployqt.exe" --qmldir $projectDir "$buildDir\PlanClient.exe"

Write-Host "Refreshing payload..."
if (Test-Path $payloadDir) {
    Remove-Item -Recurse -Force $payloadDir
}
New-Item -ItemType Directory -Path $payloadDir | Out-Null
Copy-Item -Recurse -Force "$buildDir\*" $payloadDir

Write-Host "Building installer..."
Push-Location $configDir
& "$ifwBin\binarycreator.exe" -c config\config.xml -p packages PlanClientInstaller.exe
Pop-Location

Write-Host "Building repository..."
Push-Location $configDir
& "$ifwBin\repogen.exe" -p packages repository
Pop-Location

Write-Host "Done. Output in packaging/ifw"
