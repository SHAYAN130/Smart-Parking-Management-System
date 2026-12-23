# Presentation: Smart Parking Management System

## Slide 1 — Title

Smart Parking Management System<br>
Intelligent Parking Allocation and Management Software<br>
C++17 • Qt 6 • SQLite • Manual DSA

## Slide 2 — Problem

- Slot availability changes continuously.
- Duplicate registrations and inconsistent allocations cause errors.
- Full facilities need an orderly waiting process.
- Charges and historical transactions should be retained.

## Slide 3 — Objectives

- Allocate or queue vehicles automatically.
- Keep FCFS processing when spaces are freed.
- Implement visible custom DSA structures.
- Provide a browser dashboard on localhost and an optional desktop interface.
- Persist application state using SQLite.

## Slide 4 — Technology and Architecture

- Qt 6 Network for the loopback HTTP server; Qt Widgets/Charts for the optional desktop UI
- `ParkingSystem` as application logic and DSA model
- `ParkingDatabase` as transactional SQLite persistence
- `ParkingGraph` for nearest-zone BFS

## Slide 5 — Data Structures

- Array: fixed-capacity parking spaces
- Singly linked list: currently parked vehicles
- Linked queue: waiting vehicles (FCFS)
- Linked stack: newest-first parking history
- Chained hash table: registration index
- Adjacency matrix graph: six parking zones

## Slide 6 — Vehicle Arrival and Exit

Arrival validates and checks for duplicates, scans the slot array, then parks or enqueues. Exit finds the vehicle, bills it, pushes history, frees the slot, and promotes the waiting queue head.

## Slide 7 — Sorting and Search

- Linear search: O(N)
- Chained hash lookup: average O(1), worst O(N)
- Linked-list Merge Sort by registration, time, or slot: O(N log N)

## Slide 8 — Database

SQLite tables: vehicles, parking slots, active parking records, waiting queue, parking history, settings. A partial unique index prevents more than one active record per registration.

## Slide 9 — User Interface

Browser: Dashboard • Parking Slots • Vehicles • Waiting Queue • Parking History • Settings<br>
Optional Qt desktop: includes Reports and zone/availability views

## Slide 10 — Intelligent Features

- Nearest available zone via graph BFS
- Hourly availability estimate from recent completed sessions
- Daily and monthly revenue summaries
- Configurable capacity and fee rates

## Slide 11 — Complexity

- Slot allocation: O(S)
- Queue operations: O(1)
- Merge Sort: O(N log N)
- Graph BFS using adjacency matrix: O(V²)

## Slide 12 — Validation Status

CMake configured and compiled/linked the localhost app and test targets. Windows Application Control blocked starting the generated executable, so browser/API runtime checks remain pending. Do not claim runtime tests passed until run on an authorized Windows machine.

## Slide 13 — Limitations and Future Work

- Local, single-process use
- Maximum 20 slots
- Heuristic forecast rather than a trained model
- Future: reservations, multi-user database, payment, plate recognition, installer

## Slide 14 — Conclusion

The project combines a real parking workflow, manual DSA implementations, Qt desktop screens, SQLite persistence, and a documented Windows build process.
