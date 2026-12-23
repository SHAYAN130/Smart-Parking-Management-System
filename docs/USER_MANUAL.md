# User Manual

## Start the Browser Application

Run `scripts\run.ps1` from PowerShell or launch the deployed `smart_parking.exe`. The app starts its local server and opens `http://127.0.0.1:8080` in your browser. Keep the application process open while using the browser page. The server listens on this computer only. To open the original desktop interface, run `scripts\run.ps1 -Desktop`.

The first launch creates a local SQLite database. If schema or database initialization fails, the application shows a startup error instead of silently starting with empty data.

## Dashboard

View total, available, occupied, and waiting counts, total historical revenue, recent exits, and an occupancy chart.

## Parking Slots

Each card shows a slot number and either **Available** (green) or the active registration (red).

## Park a Vehicle

1. Open **Vehicles**.
2. Enter a registration and owner name.
3. Choose **Car** or **Motorcycle**.
4. Click **Register vehicle**.
5. If a slot is open, it is assigned automatically. If not, the vehicle is added to the FCFS queue.
6. Duplicate active or waiting registrations are rejected.

## Search or Update

- Use the table search field to filter by registration, owner, type, or slot.
- Use **Search exact registration** to run the C++ linear-search operation for a parked vehicle.

## Vehicle Exit and Receipt

Click **Check out** for a parked vehicle. The system calculates the fee from configured rates, records the exit, frees the slot, and parks the first queued vehicle immediately if the queue is non-empty. The page displays the fee confirmation.

Partial hours are rounded up. Defaults are Rs. 50 for the first hour and Rs. 30 for each additional hour.

## Sort Vehicles

Choose registration, entry time, or slot number from the sort menu. This uses the linked-list Merge Sort implemented in the C++ DSA layer.

## Waiting Queue and History

- **Waiting queue** lists queue position and vehicle details in FCFS order.
- **Parking history** lists registration, owner/category snapshot, slot, entry/exit times, and fee. Use its filter to search; click a column heading to sort the visible table.

## Settings

Set capacity from 1 to 20 and configure first/additional hourly rates. Reducing capacity is rejected if it would exclude a currently occupied slot. Click **Save settings** to commit the new state to SQLite.

## Data and Backup

The database resides in the current Windows user's Qt application-data directory. Close the app before copying `smart_parking.sqlite` to make a backup. Do not copy the database into a public GitHub repository; it can contain registration and owner information.
