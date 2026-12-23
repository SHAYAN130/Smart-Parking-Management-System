# Smart Parking Management System

A university-level C++ console application demonstrating manual array, singly linked list, linked queue, linked stack, linear search, sorting, file persistence, and parking allocation.

## Features

- Automatic parking-slot allocation
- Vehicle exit and first-in-first-out waiting queue processing
- Duplicate registration validation
- Linear vehicle search
- Parking history and statistics
- Registration and parking-time sorting
- Linked-node queue and stack implementation
- Persistent records in `data/parking_records.txt`
- Fee calculation

## Parking Fee

- First hour: Rs. 50
- Each additional hour: Rs. 30
- Partial hours are rounded up to the next hour

## Requirements

- Windows 11
- MinGW-w64 GCC 17 or newer
- Visual Studio Code
- C/C++ VS Code extension
- Git

## Build

Open this folder in PowerShell and run:

```powershell
$env:Path = "$env:LOCALAPPDATA\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\mingw64\bin;$env:Path"
g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude src/main.cpp src/ParkingSystem.cpp -o build/smart_parking.exe
.\build\smart_parking.exe
```

## Run Tests

```powershell
g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude tests/test_parking.cpp src/ParkingSystem.cpp -o build/test_parking.exe
.\build\test_parking.exe
```

The test suite passed 21 checks in the verified development run.

## Project Structure

```text
Smart-Parking/
|-- include/ParkingSystem.h
|-- src/ParkingSystem.cpp
|-- src/main.cpp
|-- tests/test_parking.cpp
|-- data/parking_records.txt
|-- build/
|-- docs/
|-- .vscode/
|-- README.md
|-- .gitignore
```

## Manual Test Matrix

| ID | Input | Expected result |
|---|---|---|
| TC01 | Park BCA-101 | Success and slot assigned |
| TC04 | Park when 2 of 2 slots occupied | Vehicle enters waiting queue |
| TC06 | Exit BCA-101 | Vehicle removed and fee shown |
| TC07 | Exit while queue is not empty | First waiting vehicle assigned immediately |
| TC10 | Park duplicate registration | Duplicate rejected |
| TC11 | Empty registration | Invalid input rejected |
| TC12 | Search unknown registration | Vehicle not found |
| TC17 | Restart after save | Parked records restored |

## GitHub Setup

```powershell
git init
git add .
git commit -m "Add complete Smart Parking Management System"
git branch -M main
git remote add origin https://github.com/YOUR_USERNAME/smart-parking-management-system.git
git push -u origin main
```

Create the GitHub repository first. Replace `YOUR_USERNAME` with the actual account name.
