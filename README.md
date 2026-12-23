# Smart Parking Management System

A local browser application for intelligent parking allocation, built with C++17, Qt 6 Network, SQLite, and manually implemented DSA structures. It listens only on `127.0.0.1`; no parking data is sent to an external service. The original Qt desktop window remains available.

## Features

- Browser dashboard with occupancy, revenue, and recent activity
- Color-coded parking-slot grid
- Vehicle entry, exit fee receipt, exact-registration search, and Merge Sort
- Linked FCFS waiting queue with automatic next-vehicle allocation
- Parking history search, dashboard statistics, and configurable fee rates
- SQLite persistence with schema constraints and transactional snapshots
- Manual array, singly linked list, linked queue, linked stack, chained hash table, and graph

## Requirements

- Windows 11, Visual Studio Code, and the Microsoft C/C++ extension
- CMake 3.21 or later
- Qt 6 MinGW kit with Widgets, Sql, Charts, and Network
- The MinGW compiler that matches the selected Qt kit
- Git

Qt libraries and MinGW must use compatible builds. The project was configured with Qt 6.10.3 and MinGW GCC 13.1.0.

## Configure and Build

The PowerShell build script defaults to:

- Qt: `C:\Qt\6.10.3\mingw_64`
- Matching MinGW: `C:\Qt\Tools\mingw1310_64`
- CMake: `C:\Program Files\CMake\bin`

If installed elsewhere, set environment variables in the same PowerShell window:

```powershell
$env:QT_ROOT = "D:\Qt\6.10.3\mingw_64"
$env:QT_MINGW_ROOT = "D:\Qt\Tools\mingw1310_64"
```

From the project directory:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1 -Tests
```

Build without running tests:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1
```

The build output is `build\qt\smart_parking.exe`. Start the browser interface from PowerShell:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\run.ps1
```

The application starts a local server and opens `http://127.0.0.1:8080`. Keep the app running while using the page. To use the original native Qt window instead:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\run.ps1 -Desktop
```

VS Code provides matching build, test, run, and release tasks in **Terminal → Run Task**.

## Tests

`parking_tests` covers allocation, linked structures, duplicate checks, linear/hash search, Merge Sort, fees, capacity and graph traversal. `database_tests` covers SQLite schema setup, snapshot save, restore, queue/history state and persisted rates.

Test execution status for this environment is recorded in [TEST_CASES.md](docs/TEST_CASES.md). Windows Application Control currently blocks the locally built application executable on this computer, so the localhost UI has not yet been runtime-verified here.

## Data Location

The database is created in the current Windows user's Qt `AppDataLocation` as `smart_parking.sqlite`. It is not stored in the repository. The database uses SQLite tables for vehicles, slots, active parking records, waiting queue, parking history, and settings.

## Project Layout

```text
include/
  Database/ParkingDatabase.h
  DSA/ParkingGraph.h
  DSA/RegistrationHashTable.h
  GUI/MainWindow.h
  Web/LocalWebServer.h
  ParkingSystem.h
src/
  Database/ParkingDatabase.cpp
  DSA/ParkingGraph.cpp
  DSA/RegistrationHashTable.cpp
  GUI/MainWindow.cpp
  Web/LocalWebServer.cpp
  ParkingSystem.cpp
  main.cpp
tests/
  test_database.cpp
  test_parking.cpp
docs/
scripts/
CMakeLists.txt
web/
resources/web.qrc
```

## DSA Complexity

| Structure / operation | Time | Extra space |
|---|---:|---:|
| Slot-array scan | O(S) | O(1) |
| Linked-list linear search | O(N) | O(1) |
| Hash lookup | Average O(1), worst O(N) | O(N) index |
| FCFS queue enqueue/dequeue | O(1) | O(1) per item |
| History stack push | O(1) | O(1) per item |
| Linked-list Merge Sort | O(N log N) | O(log N) call stack |
| Graph BFS with adjacency matrix | O(V^2) | O(V) |

`S` is slot capacity, `N` active vehicles, `V` parking zones.

## Build a Release Folder

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1 -Release
```

The script builds the Release executable and stages Qt runtime dependencies and the SQLite driver in `dist\SmartParking`. This local package still needs a clean Windows-machine smoke test before publishing.

## GitHub Publishing

Create an empty repository on GitHub, then replace the URL below with the real repository URL:

```powershell
git remote add origin https://github.com/YOUR_USERNAME/smart-parking-management-system.git
git push -u origin main
```

After confirming the release folder works on a clean Windows PC, zip `dist\SmartParking`, create a GitHub Release, and attach that zip as the downloadable asset. Do not publish user database files.

## Documentation

- [Installation guide](docs/INSTALLATION.md)
- [User manual](docs/USER_MANUAL.md)
- [Architecture and database design](docs/ARCHITECTURE.md)
- [University project report](docs/PROJECT_REPORT.md)
- [Test cases and execution status](docs/TEST_CASES.md)
- [Presentation](docs/PRESENTATION.md)
- [Viva questions](docs/VIVA_QUESTIONS.md)
