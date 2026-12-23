# Smart Parking Management System

## Slide 1 - Title

Smart Parking Management System

University DSA Project

C++17 / Visual Studio Code / Windows 11

## Slide 2 - Problem

- Parking slots are limited.
- Manual allocation causes conflicts.
- Overflow vehicles need FIFO handling.
- Records must survive restart.

## Slide 3 - Objectives

- Automatic allocation
- Duplicate prevention
- Search and sorting
- Waiting queue
- History and statistics
- Persistence

## Slide 4 - DSA Structures

- Array: parking slots
- Singly linked list: parked vehicles
- Linked queue: waiting vehicles
- Linked stack: exit history
- Linear search
- Selection sorting

## Slide 5 - Architecture

- `main.cpp`: console menu
- `ParkingSystem.h`: public API and nodes
- `ParkingSystem.cpp`: implementation
- `data/parking_records.txt`: persistence

## Slide 6 - Parking Algorithm

1. Validate input.
2. Check duplicates.
3. Scan for free slot.
4. Park or queue.
5. Save.

## Slide 7 - Exit Algorithm

1. Linear search.
2. Calculate fee.
3. Push history.
4. Remove parked node.
5. Free slot.
6. Process queue.

## Slide 8 - Complexity

- Search: O(N)
- Exit: O(N)
- Queue operations: O(1)
- Sorting: O(N^2)
- Save/load: O(N+W+H)

## Slide 9 - Testing

21 automated checks passed.

Coverage includes full parking, queue processing, duplicate registration, invalid input, search, sorting, fee, history, and persistence.

## Slide 10 - Demonstration

1. Start application.
2. Park two vehicles.
3. Add a waiting vehicle.
4. Exit a vehicle.
5. Show automatic reassignment.
6. Restart and verify persistence.

## Slide 11 - Limitations and Future Work

- Console interface
- Local text storage
- Future: database, web UI, reservations, camera recognition, payments
