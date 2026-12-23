# User Manual

## Start the Application

Run `scripts\run.ps1` from PowerShell or launch the deployed `smart_parking.exe` from its release folder. The first launch creates a local SQLite database. If schema or database initialization fails, the application shows a startup error instead of silently starting with empty data.

## Dashboard

View parked and available counts, queue size, total historical revenue, recent exits, the occupancy chart, nearest open zone from Central, and the heuristic estimate based on recently completed sessions.

## Parking Slots

Each card shows a slot number and either **Available** (green) or the active registration (red). Enter a slot number or registration in the filter to narrow the grid. An amber banner indicates queued vehicles.

## Park a Vehicle

1. Open **Vehicles**.
2. Enter a registration and owner name.
3. Choose **Car** or **Motorcycle**.
4. Click **Park vehicle**.
5. If a slot is open, it is assigned automatically. If not, the vehicle is added to the FCFS queue.
6. Duplicate active or waiting registrations are rejected.

## Search or Update

- To search a parked vehicle, enter its registration and click **Search**.
- To update owner/category information, enter the registration and new values and click **Update details**.
- Double-clicking a parked vehicle row copies its visible fields into the form.

## Vehicle Exit and Receipt

Enter the active registration and click **Vehicle exit + receipt**. The system calculates a fee from the configured rates, records the exit, frees the slot, and parks the first queued vehicle immediately if the queue is non-empty. A receipt dialog shows the result.

Partial hours are rounded up. Defaults are Rs. 50 for the first hour and Rs. 30 for each additional hour.

## Sort Vehicles

Choose registration, entry time, or slot number and click **Sort records**. This uses the linked-list Merge Sort implemented in the C++ DSA layer.

## Waiting Queue and History

- **Waiting queue** lists queue position and vehicle details in FCFS order.
- **Parking history** lists registration, owner/category snapshot, slot, entry/exit times, and fee. Use its filter to search; click a column heading to sort the visible table.

## Reports

Choose **Daily** or **Monthly** to aggregate completed exits and fees by date/month.

## Settings

Set capacity from 1 to 20 and configure first/additional hourly rates. Reducing capacity is rejected if it would exclude a currently occupied slot. Click **Save settings** to commit the new state to SQLite.

## Data and Backup

The database resides in the current Windows user's Qt application-data directory. Close the app before copying `smart_parking.sqlite` to make a backup. Do not copy the database into a public GitHub repository; it can contain registration and owner information.
