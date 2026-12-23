# Architecture, UML, and Database Design

## Layered Architecture

```mermaid
flowchart LR
    Operator[Parking attendant]
    Browser[Browser UI<br/>127.0.0.1]
    Web[Loopback HTTP server<br/>LocalWebServer]
    UI[Optional desktop UI<br/>Qt MainWindow]
    Service[Application / DSA Layer<br/>ParkingSystem]
    Hash[RegistrationHashTable]
    Graph[ParkingGraph]
    DB[Database Layer<br/>ParkingDatabase]
    SQLite[(SQLite database)]
    Report[Reporting<br/>dashboard and reports]

    Operator --> Browser
    Browser <--> Web
    Operator --> UI
    Web --> Service
    UI --> Service
    Service --> Hash
    Service --> Graph
    UI --> Report
    Web <--> DB
    UI <--> DB
    DB <--> SQLite
```

The default browser client talks over HTTP to `LocalWebServer`, which binds only to `127.0.0.1`. The optional `MainWindow` uses the same `ParkingSystem` and `ParkingDatabase`. `ParkingDatabase` serializes/restores a full snapshot transactionally. This is appropriate for the fixed small facility size, but it is not intended for concurrent multi-user operation.

## Use Cases

```mermaid
flowchart TB
    Attendant[Parking attendant]
    Dashboard((View dashboard and occupancy))
    Slots((View and filter slots))
    Park((Park or queue vehicle))
    Search((Search vehicle))
    Update((Update vehicle details))
    Exit((Exit and print receipt))
    Queue((View FCFS queue))
    History((Search and sort history))
    Reports((View daily/monthly reports))
    Settings((Configure capacity and rates))

    Attendant --> Dashboard
    Attendant --> Slots
    Attendant --> Park
    Attendant --> Search
    Attendant --> Update
    Attendant --> Exit
    Attendant --> Queue
    Attendant --> History
    Attendant --> Reports
    Attendant --> Settings
```

## Class Diagram

```mermaid
classDiagram
    class MainWindow {
      +buildDashboardPage()
      +parkFromForm()
      +exitSelectedVehicle()
      +refreshAll()
    }
    class LocalWebServer {
      +start(port)
      -processRequest()
      -stateJson()
      -saveSnapshot()
    }
    class ParkingSystem {
      -ParkingSlot slotData[20]
      -ParkedNode* parkedHead
      -WaitingNode* waitingHead
      -HistoryNode* historyHead
      -RegistrationHashTable registrationIndex
      +parkVehicle()
      +exitVehicle()
      +searchVehicle()
      +searchVehicleHashed()
      +sortParkedVehicles()
      +predictAvailabilityForHour()
    }
    class RegistrationHashTable {
      -Entry* buckets[127]
      +insert()
      +find()
      +remove()
    }
    class ParkingGraph {
      -bool adjacency[6][6]
      +nearestAvailableZone()
    }
    class ParkingDatabase {
      -QSqlDatabase database
      +initializeSchema()
      +saveSnapshot()
      +loadInto()
    }
    class SQLite {
      <<database>>
      vehicles
      parking_slots
      parking_records
      waiting_queue
      parking_history
      settings
    }
    MainWindow --> ParkingSystem
    MainWindow --> ParkingGraph
    MainWindow --> ParkingDatabase
    LocalWebServer --> ParkingSystem
    LocalWebServer --> ParkingDatabase
    ParkingSystem --> RegistrationHashTable
    ParkingDatabase --> SQLite
```

## Activity Diagram: Entry and Exit

```mermaid
flowchart TD
    Start([Start]) --> Form[Enter registration and details]
    Form --> Valid{Fields valid?}
    Valid -- no --> Error[Show validation error]
    Error --> Form
    Valid -- yes --> Duplicate{Registration active or queued?}
    Duplicate -- yes --> Reject[Reject duplicate]
    Duplicate -- no --> Free{Free slot?}
    Free -- yes --> Park[Add linked-list node and hash entry]
    Free -- no --> Queue[Enqueue waiting node]
    Park --> Save[Save database snapshot]
    Queue --> Save
    Save --> Done([Complete])

    ExitStart([Vehicle exit]) --> Lookup[Hash lookup active registration]
    Lookup --> Found{Found?}
    Found -- no --> NotFound[Show not found]
    Found -- yes --> Fee[Calculate duration and fee]
    Fee --> History[Push history stack node]
    History --> FreeSlot[Remove active node and free slot]
    FreeSlot --> QueueEmpty{Waiting queue empty?}
    QueueEmpty -- no --> Promote[Dequeue head and park it]
    QueueEmpty -- yes --> SaveExit[Save snapshot]
    Promote --> SaveExit
    SaveExit --> Receipt[Display receipt]
```

## Allocation Flowchart

```mermaid
flowchart TD
    A[New arrival] --> B{Duplicate?}
    B -- yes --> C[Reject]
    B -- no --> D[Scan slot array from slot 1]
    D --> E{Available slot found?}
    E -- yes --> F[Insert active linked node and hash index]
    E -- no --> G[Append linked queue node]
    F --> H[Commit SQLite snapshot]
    G --> H
```

## SQLite Entity-Relationship Diagram

```mermaid
erDiagram
    VEHICLES {
      text registration PK
      text owner_name
      text vehicle_type
    }
    PARKING_SLOTS {
      int slot_number PK
      text zone
      int occupied
    }
    PARKING_RECORDS {
      int id PK
      text registration FK
      int slot_number FK
      int entry_time
      int exit_time
      int fee
    }
    WAITING_QUEUE {
      int position PK
      text registration FK
    }
    PARKING_HISTORY {
      int id PK
      text registration FK
      text owner_name
      text vehicle_type
      int slot_number
      int entry_time
      int exit_time
      int fee
    }
    SETTINGS {
      text setting_key PK
      text setting_value
    }
    VEHICLES ||--o{ PARKING_RECORDS : owns
    VEHICLES ||--o{ WAITING_QUEUE : waits
    VEHICLES ||--o{ PARKING_HISTORY : has_history
    PARKING_SLOTS ||--o{ PARKING_RECORDS : assigned
```

`parking_records` contains active records in the snapshot; `parking_history` contains completed sessions. Historical owner/category fields are stored on each history record so a later vehicle-detail change does not rewrite the past receipt.

## DSA Complexity

| Structure / algorithm | Typical complexity |
|---|---|
| Slot array scan | O(S) time, O(1) extra space |
| Parked linked-list linear search | O(N) time, O(1) extra space |
| Chained hash lookup | Average O(1), worst O(N), O(N) index space |
| Queue append / dequeue | O(1) each |
| History stack push | O(1) |
| Linked-list Merge Sort | O(N log N) time, O(log N) stack |
| Graph BFS with adjacency matrix | O(V^2) time, O(V) auxiliary space |
| Database snapshot | O(S+N+W+H) time |
