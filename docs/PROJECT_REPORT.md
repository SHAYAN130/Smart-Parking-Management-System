# Smart Parking Management System

## Abstract

The Smart Parking Management System is a Windows application built with C++17, Qt 6, and SQLite. Its default interface is a browser dashboard served only on `127.0.0.1`; an optional Qt desktop window is also retained. It assigns parking slots, manages an FCFS waiting queue, records exits and charges, visualizes occupancy, and preserves data between launches. The application uses explicit manual implementations of an array, singly linked list, linked queue, linked stack, chained hash table, graph traversal, and linked-list Merge Sort. SQLite supplies durable storage while the in-memory DSA structures remain visible and active in the program logic.

## 1. Introduction

Drivers and attendants need a reliable way to discover available spaces and retain parking transactions. A manual paper process can assign the same space twice, loses queue order, and makes history and fee calculation error-prone. This project provides a small, single-facility parking manager with a local browser UI, optional desktop UI, and local storage.

## 2. Problem Statement

Design a program that assigns a slot when available, queues excess arrivals, processes the first waiting vehicle at exit, detects duplicate active registrations, bills by configurable hourly rates, and restores active state and history from a local database.

## 3. Objectives

- Implement the required DSA structures manually in C++.
- Provide a browser dashboard on loopback and retain the Qt desktop interface.
- Store normalized vehicle, slot, active record, queue, history, and settings data in SQLite.
- Keep the database and in-memory structures consistent after each operation.
- Offer basic reporting, a zone graph lookup, and a history-based availability estimate.
- Provide build, test, and release scripts suitable for Windows.

## 4. Scope

The application targets one local parking facility with a configurable capacity from 1 to 20 spaces. It is a single-process local application; its HTTP server binds only to the loopback interface and requires no external network access. Rates, occupancy, historical records, and queue contents are local to the Windows user profile.

## 5. Requirements

### Functional

1. Park cars and motorcycles and assign the lowest free slot.
2. Reject a duplicate registration already parked or waiting.
3. Add a vehicle to a FIFO queue when the facility is full.
4. Exit a vehicle, calculate its charge, and transfer the first waiting vehicle.
5. Search an active vehicle with both linear and hash search.
6. Update owner/category details for an active vehicle.
7. Display/filter slot, vehicle, queue, and history views.
8. Sort active vehicles by registration, time, or slot.
9. Display occupancy, recent activity, daily/monthly reports, and total revenue.
10. Configure facility capacity and fee rates.
11. Estimate availability for an hour from recent completed sessions.
12. Persist state in SQLite and restore it at next startup.

### Non-Functional

- Error messages are shown for database, validation, and capacity failures.
- Database snapshot changes are committed transactionally.
- The executable is built with Qt's matching MinGW kit.
- The application has no external network requirement and does not transmit parking data off-device.

## 6. Software and Hardware Requirements

- Windows 11 x64
- Visual Studio Code and Microsoft C/C++ extension
- CMake 3.21+
- Qt 6 MinGW build with Widgets, Sql, Charts, and Network
- Matching MinGW compiler and runtime; this workspace used GCC 13.1.0 from the Qt kit
- SQLite driver plugin `qsqlite`
- Git
- Any Windows 11 PC capable of running Qt 6 desktop applications

## 7. Architecture

The browser UI sends requests to a loopback-only `LocalWebServer`, which calls `ParkingSystem` and `ParkingDatabase`. The optional Qt desktop GUI uses the same model. The database is the durable source; the custom structures are the in-memory operational model. `ParkingGraph` provides nearest-zone traversal, and reporting reads history nodes.

See [ARCHITECTURE.md](ARCHITECTURE.md) for the architecture, use-case, class, activity, flow, and relational diagrams.

## 8. Data Structures and Algorithms

### Array — Parking Slots

`ParkingSlot slotData[MAX_SLOTS]` stores slot number and occupancy. Allocation scans for the first unoccupied slot.

### Singly Linked List — Parked Vehicles

`ParkedNode` stores one active `VehicleRecord` and its next pointer. New parked nodes are inserted at the head. Exiting unlinks the matching node.

### Linked Queue — Waiting Vehicles

`WaitingNode` nodes are appended through a tail pointer and removed from the head, preserving FCFS ordering.

### Linked Stack — Parking History

`HistoryNode` records are pushed at the head on exit. The newest history item is displayed first.

### Chained Hash Table — Registration Index

`RegistrationHashTable` has 127 buckets and manually allocated collision chains. It indexes active `ParkedNode` addresses for average O(1) lookup. The index is updated during insert, exit, and database restore. Sorting links existing nodes, so indexed node addresses remain valid.

### Graph — Parking Zones

`ParkingGraph` stores an undirected adjacency matrix of six zones. Breadth-first search finds the nearest zone containing an available slot. The dashboard also estimates availability for the current hour from completed sessions in the prior 30 days; it shows the number of sampled days and leaves the estimate unavailable when there are no samples.

### Merge Sort

The custom top-down Merge Sort relinks nodes by registration, entry time, or slot number. Vehicle nodes are not copied or reallocated, preserving hash references.

## 9. Complexity

| Operation | Time | Extra space |
|---|---:|---:|
| Find free slot | O(S) | O(1) |
| Park (duplicate queue check + slot scan) | O(W + S) average hash | O(1) plus new node |
| Linear vehicle search | O(N) | O(1) |
| Hash lookup | Average O(1), worst O(N) | O(N) index |
| Exit from active list | O(N) unlink, O(1) index lookup | O(1) plus history node |
| Queue append/remove | O(1) | O(1) per node |
| History push | O(1) | O(1) per node |
| Merge Sort | O(N log N) | O(log N) recursion |
| Zone BFS (adjacency matrix) | O(V^2) | O(V) |
| SQLite snapshot save/restore | O(N + W + H + S) | O(1) application-side iteration |

`S` is slot capacity; `N`, `W`, and `H` are parked, waiting, and history counts; `V` is the number of zones.

## 10. Database Design

SQLite tables are `vehicles`, `parking_slots`, `parking_records`, `waiting_queue`, `parking_history`, and `settings`. Primary keys prevent duplicate vehicle identities and queue positions. Foreign keys connect records to vehicles and active records to slots. A partial unique index allows at most one active parking record per registration. The application enables foreign keys for each connection.

Each user mutation builds and commits a complete snapshot in one transaction. If a database write fails, the UI reports the error and restores the last committed snapshot into the DSA model. This approach is intentionally simple for a small, single-user facility; a multi-user deployment should use incremental CRUD transactions and concurrency control.

## 11. Algorithms

### Arrival

1. Trim/normalize registration and validate fields.
2. Check active hash index and waiting queue for duplicates.
3. Scan the slot array for a free slot.
4. Insert an active linked node and hash entry, or append a waiting node.
5. Save the new snapshot.

### Exit

1. Find the active node through the registration hash table.
2. Round duration up to a whole hour and calculate configured charge.
3. Push a history node.
4. Remove the active node and clear its slot.
5. Dequeue the oldest waiting record and park it in the free slot, if any.
6. Commit the new snapshot.

### Availability Estimate

For each completed session in the last 30 calendar days, the estimator checks whether it overlaps the requested hour on each observed date. It computes the average occupied spaces for sampled dates and converts that value to an availability percentage. It is a small-project heuristic, not a guarantee or machine-learning forecast; currently active sessions are not included in historical samples.

## 12. User Interface

The default browser UI includes Dashboard, Parking Slots, Vehicles, Waiting Queue, Parking History, and Settings pages. An optional Qt desktop interface retains Reports and zone/availability views. The browser assets are embedded in the executable; the HTTP API serves them and the SQLite-backed DSA model on `127.0.0.1:8080`. No screenshot is included because Windows Application Control blocked launching the locally built program, so browser rendering has not been verified.

## 13. Testing and Results

CMake configured and compiled/linked the localhost application, DSA test executable, and SQLite integration test executable. Windows Application Control blocked the new executable, so the current Qt/SQLite test cases, HTTP API, and browser flows could not be executed here. The detailed distinction between compiled, syntax-checked, and currently blocked tests is in [TEST_CASES.md](TEST_CASES.md). Do not treat compilation as a passed runtime test.

## 14. Limitations

- Facility capacity is at most 20 spaces.
- One local Windows process is supported; no shared remote users.
- Availability estimates use only completed local sessions and are heuristic.
- No payment gateway, reservation calendar, camera, or emergency priority policy is included.
- A release folder has not yet been smoke-tested on a clean Windows PC.

## 15. Future Enhancements

- Incremental database service transactions and robust schema migrations
- More parking zones and route weights based on actual walking distances
- Better forecasting with arrival/departure history and confidence intervals
- User roles, reservations, payment provider integration, and plate recognition
- GUI automation tests and signed installer

## 16. Conclusion

The application combines a practical parking workflow with manually implemented DSA structures, a loopback browser UI, an optional Qt desktop window, a local SQLite database, reports, and Windows build/deployment scripts. Its build completed in this environment, while runtime validation remains pending because of a machine policy that blocked the application executable.

## References

- ISO C++17 standard and GCC documentation
- Qt 6 Widgets, Qt Charts, and Qt SQL documentation
- SQLite documentation
- CMake documentation
- Microsoft Visual Studio Code C++ documentation
