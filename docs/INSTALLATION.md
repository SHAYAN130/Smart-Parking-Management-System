# Windows 11 Installation and Build Guide

## 1. Check Existing Tools

Run in PowerShell:

```powershell
code --version
git --version
cmake --version
g++ --version
```

For this project, use Qt's MinGW compiler rather than an arbitrary GCC version. Qt and MinGW must be compatible.

## 2. Install VS Code and Extensions

If needed:

```powershell
winget install --exact --id Microsoft.VisualStudioCode
code --install-extension ms-vscode.cpptools
```

The VS Code CMake build is driven by the included PowerShell script, so a separate CMake extension is optional.

## 3. Install CMake and Git

```powershell
winget install --exact --id Kitware.CMake
winget install --exact --id Git.Git
```

Restart VS Code/PowerShell after installing tools so the PATH is refreshed.

## 4. Install Qt 6.10.3 and Matching MinGW

The tested kit in this workspace is Qt 6.10.3 `win64_mingw` with GCC 13.1.0. One command-line installation option is:

```powershell
python -m pip install --user aqtinstall
winget install --exact --id 7zip.7zip
$env:Path = "C:\Program Files\7-Zip;$env:APPDATA\Python\Python311\Scripts;$env:Path"
python -m aqt install-qt windows desktop 6.10.3 win64_mingw -m qtcharts -O C:\Qt --timeout 90
python -m aqt install-tool windows desktop tools_mingw1310 qt.tools.win64_mingw1310 -O C:\Qt --timeout 90
```

The expected paths are:

- `C:\Qt\6.10.3\mingw_64`
- `C:\Qt\Tools\mingw1310_64`

Alternatively, use Qt's official installer and select the Qt 6 MinGW desktop kit, Charts, and the matching MinGW 13.1 toolchain. Qt accounts, licensing terms, and component availability are governed by Qt. Review the applicable Qt open-source/commercial license before redistributing Qt binaries.

Qt's `QSQLITE` driver is installed as `plugins\sqldrivers\qsqlite.dll`; no separate SQLite installation is needed for this Qt SQL implementation.

## 5. Configure a Non-Default Installation

In the PowerShell terminal that will build:

```powershell
$env:QT_ROOT = "D:\Qt\6.10.3\mingw_64"
$env:QT_MINGW_ROOT = "D:\Qt\Tools\mingw1310_64"
```

If these variables are not set, `scripts\build.ps1` uses the default paths above.

## 6. Build and Test

From `E:\DSA PROJECT`:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1 -Tests
```

The script configures CMake and compiles the localhost application and both test executables. With `-Tests`, it also runs CTest. A successful build ends with `Built target smart_parking`. Runtime test results are environment dependent; consult [TEST_CASES.md](TEST_CASES.md).

## 7. Run

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\run.ps1
```

The application opens `http://127.0.0.1:8080` in your browser. Keep its process open while using the page. To use the optional native Qt window, add `-Desktop` to the run script command. The database is created under Qt's Windows `AppDataLocation` for this application, not in the source folder.

## 8. VS Code

1. Select **File → Open Folder** and choose the project root.
2. Select **Terminal → Run Task**.
3. Choose **CMake: build Smart Parking**, **CMake: build and run DSA tests**, **Run Smart Parking**, or **CMake: create release package**.
4. Use **Run → Start Debugging** after building to use `.vscode\launch.json`.

## 9. Troubleshooting

- **CMake cannot find Qt6:** verify `QT_ROOT` points to the kit directory containing `lib\cmake\Qt6\Qt6Config.cmake`.
- **Compiler ABI errors:** use the GCC supplied for the same Qt MinGW kit, not another MinGW installation.
- **QSQLITE driver unavailable:** verify `plugins\sqldrivers\qsqlite.dll` exists and the Qt plugin path is available.
- **Missing Qt DLL on launch:** use `scripts\run.ps1` or deploy with `windeployqt`.
- **PowerShell says script execution is disabled:** run the provided `powershell.exe -ExecutionPolicy Bypass -File ...` command.
- **Windows Application Control blocks the app:** the build may still compile/link, but the localhost server cannot start until an administrator-approved policy permits the executable. Do not disable system security controls.
- **Qt download timeout:** retry the aqtinstall command; `--timeout 90` provides a longer connection timeout.
