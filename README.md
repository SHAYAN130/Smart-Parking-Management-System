# Smart Parking Management System

A beginner-friendly parking dashboard made with **HTML, CSS, Bootstrap, JavaScript, Python Flask, and SQLite**. It runs locally at **http://127.0.0.1:5000** and keeps its records on your computer.

## Features

- Live dashboard for total, occupied, and available spaces
- Visual parking-space cards with green available and red occupied states
- Register cars and motorcycles; assign the first available space automatically
- Add arrivals to a first-come, first-served waiting queue when the lot is full
- Check out a parked vehicle, calculate its fee, save history, and promote the next queued vehicle
- Search active and waiting vehicles by registration
- Filter parked vehicles and completed parking history
- SQLite persistence and sample records on a new/empty database
- Responsive Bootstrap-based layout with a custom visual theme

## Requirements

- Windows 11
- Python 3.10 or later
- A web browser
- Internet access for the Bootstrap stylesheet CDN; the local CSS still provides the page layout if the CDN is unavailable

SQLite is included with Python. Flask is the only third-party Python package.

## Run on localhost

Open PowerShell in `E:\DSA PROJECT`:

```powershell
cd "E:\DSA PROJECT"
python --version
python -m pip install -r requirements.txt
python app.py
```

Open **http://127.0.0.1:5000** in your browser. Keep the PowerShell window open while using the app. Stop the server with **Ctrl+C**.

Alternatively, double-click `run_flask.ps1` from PowerShell or run:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\run_flask.ps1
```

For a separate virtual environment:

```powershell
cd "E:\DSA PROJECT"
python -m venv .venv
.\.venv\Scripts\Activate.ps1
python -m pip install -r requirements.txt
python app.py
```

The VS Code Python interpreter should be `.venv\Scripts\python.exe` when using a virtual environment.

## Sample data and SQLite file

The default database is `parking.db` in the project folder. On a new/empty database, the app adds four sample active vehicles and three completed visits. It does not re-seed a database that already contains parking or history records.

An earlier prototype database with the columns `reg`, `vehicle_type`, and `slot` is migrated automatically. Its records are kept in `vehicles_legacy` and active rows are copied into the current schema. A backup copy is still recommended before any database migration.

To select another SQLite file for a run:

```powershell
$env:SMART_PARKING_DB = "E:\DSA PROJECT\data\my-parking.sqlite"
python app.py
```

Do not commit a database containing real vehicle registrations or owner names. Database files and local Python cache/virtual-environment folders are ignored by Git.

## DSA implementation

The DSA structures are implemented directly in [parking_dsa.py](parking_dsa.py); Flask uses those structures for each request, and SQLite reloads them after a restart.

| Structure | Use in this project | Time complexity |
|---|---|---|
| Fixed-size array | Stores each numbered parking space and its vehicle | Find a free space: O(S); read one space: O(1) |
| Singly linked list | Holds currently parked vehicle records | Search/removal: O(N); add at head: O(1) |
| Linked queue | Holds arrivals when all spaces are occupied | Enqueue/dequeue: O(1); duplicate search: O(W) |
| Linked stack | Keeps completed visits newest-first | Push: O(1); list history: O(H) |
| Linear search | Finds an active or waiting registration | O(N + W) |

`S` is the number of parking spaces, `N` the parked-vehicle count, `W` the waiting count, and `H` the history count.

## Project files

```text
app.py                  Flask routes and SQLite persistence
parking_dsa.py          Manual array, linked list, queue, and stack
templates/index.html    Dashboard structure and Bootstrap
static/style.css        Responsive dashboard styling
static/app.js           Browser interactions and API requests
parking.db              Local SQLite data (created/migrated at first run)
requirements.txt        Flask dependency
tests/test_flask_app.py Focused DSA, API, queue, fee, and persistence tests
run_flask.ps1           Windows PowerShell launcher
```

The earlier C++/Qt implementation remains in `src/`, `include/`, `CMakeLists.txt`, and its Qt scripts. `python app.py` starts the Flask application requested here.

## Run tests

From the project directory:

```powershell
python -m unittest discover -s tests -p "test_flask_app.py" -v
```

The Flask tests use temporary SQLite files and do not alter your parking data.

## GitHub

The repository is already initialized. To publish new commits after reviewing them:

```powershell
git status
git add app.py parking_dsa.py templates static requirements.txt README.md run_flask.ps1 tests\test_flask_app.py .gitignore
git commit -m "Add Flask smart parking dashboard"
git push
```

The repository's Git remote and GitHub publishing credentials are managed separately from the local Flask app. This project setup does not create a GitHub Release or upload an executable.
