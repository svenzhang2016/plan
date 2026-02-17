# Qt Installer Framework packaging

This folder contains the Qt IFW configuration for building an installer with MaintenanceTool auto-updates.

## Structure
- config/config.xml - Installer metadata
- packages/com.plan.client/meta/package.xml - Package metadata
- packages/com.plan.client/meta/installscript.qs - Optional custom logic
- packages/com.plan.client/data/ - Application payload (copied during build)

## Build steps (Windows example)
1) Build the app
   cmake --build "F:\plan\build" --config Release

2) Deploy Qt runtime into a staging dir
   D:\Qt6\6.8.0\msvc2022_64\bin\windeployqt.exe --qmldir F:\plan\client F:\plan\build\Release\PlanClient.exe

3) Prepare payload
   - Copy F:\plan\build\Release contents into packages/com.plan.client/data

4) Build installer
   D:\Qt\Tools\QtInstallerFramework\4.6\bin\binarycreator.exe \
     -c config\config.xml \
     -p packages \
     PlanClientInstaller.exe

5) Build online repository (for updates)
   D:\Qt\Tools\QtInstallerFramework\4.6\bin\repogen.exe \
     -p packages \
     repository

## Notes
- Update the versions in config.xml and package.xml together.
- For auto-updates, host the repository folder on HTTPS and set the repository URL in config.xml.
