# Smart Parking Management System

## Abstract

The Smart Parking Management System is a C++ console application that manages vehicle entry, exit, slot allocation, waiting vehicles, parking history, fees, and persisted records. It demonstrates manual DSA structures: an array for slots, a singly linked list for parked vehicles, a linked queue for waiting vehicles, a linked stack for history, linear search, selection sorting, and a linked-list allocation algorithm.

## 1. Introduction

Manual parking management becomes unreliable when records grow and slots become unavailable. This project provides a structured application for small parking facilities. It runs on Windows and stores records in a text file.

## 2. Problem Statement

The system must assign slots, reject duplicate registrations, hold overflow vehicles in FIFO order, remove exited vehicles, process waiting vehicles, calculate fees, and retain data after restart.

## 3. Objectives

- Implement and demonstrate manual DSA structures
- Apply automatic slot allocation
- Maintain waiting and history records
- Provide persistent and validated operations
- Build a documented and testable console project

## 4. Scope

The project covers one fixed parking facility with a maximum of 20 configured slots and a default configuration of 10 slots. It supports console use and local text-file storage.

## 5. Functional Requirements

1. Park a vehicle.
2. Assign the lowest available slot number.
3. Place overflow vehicles in a FIFO waiting queue.
4. Remove a parked vehicle.
5. Assign the first waiting vehicle to the newly freed slot.
6. Search by registration.
7. Display parked vehicles and slot status.
8. Display waiting vehicles and history.
9. Sort parked records.
10. Calculate fees.
11. Save and load records.

## 6. Non-Functional Requirements

- Usable console interface
- Input validation
- Persistent local data
- Modular C++ source
- Linear or linked manual processing
- Clear source documentation

## 7. System Architecture

`main.cpp` provides the console controller. `ParkingSystem.h` declares the public API and node structures. `ParkingSystem.cpp` implements allocation, linked structures, persistence, sorting, searching, and statistics.

## 8. Data Structures

### Parking Slot Array

The fixed `ParkingSlot slots[MAX_SLOTS]` array stores slot numbers and occupancy flags. Allocation scans the array for the first available slot.

### Singly Linked Parked List

`ParkedNode` contains a `VehicleRecord` and `next`. Insertions add to the head.

### Linked Waiting Queue

`WaitingNode` nodes are added at `waitingTail` and removed from `waitingHead`, providing FIFO behavior.

### Linked History Stack

`HistoryNode` is pushed at `historyHead`, so the newest exit is displayed first.

## 9. Algorithm Summary

### Park

1. Normalize and validate registration, owner, and type.
2. Search parked and waiting records for duplicates.
3. Find the first free array slot.
4. Insert a new parked linked node or waiting queue node.
5. Save records.

### Exit

1. Search for the registration in the parked linked list.
2. Calculate duration and fee.
3. Push an exit record onto the history stack.
4. Remove the parked node and free the array slot.
5. Dequeue the first waiting vehicle and assign the freed slot.
6. Save records.

### Search

Traverse the parked linked list and compare normalized registration strings.

### Sort

Selection sorting traverses the linked list and swaps complete `VehicleRecord` values.

## 10. Complexity Analysis

| Operation | Time | Space |
|---|---:|---:|
| Find available slot | O(S) | O(1) |
| Park vehicle | O(N) duplicate scan + O(S) slot scan | O(1) |
| Linear search | O(N) | O(1) |
| Exit | O(N) | O(1) |
| Queue enqueue | O(1) | O(1) |
| Queue dequeue | O(1) | O(1) |
| History push/display | O(1)/O(H) | O(1) |
| Registration/time sort | O(N^2) | O(1) |
| Save/load | O(N + W + H) | O(1) |

Here S is the configured slot count, N parked vehicles, W waiting vehicles, and H history records.

## 11. Persistence Format

The pipe-delimited file under `data/` uses:

- `P|registration|owner|type|slot|entryTime`
- `W|registration|owner|type`
- `H|registration|owner|type|slot|entryTime|exitTime|fee`

Pipe and backslash characters are escaped.

## 12. Test Results

The focused test executable passed 21 checks with 0 failures, covering parking, capacity, waiting, exit, queue processing, duplicate handling, invalid input, search, sorting, fee calculation, history, and restart loading.

## 13. Limitations

- Console interface only
- Local text-file storage
- Fixed in-process slot capacity
- Time uses the local system clock
- No concurrent multi-user database access

## 14. Future Enhancements

- Graphical or web interface
- Database storage
- Online reservations
- Number-plate recognition
- Payment integration
- Role-based administration

## 15. Conclusion

The project demonstrates a complete parking workflow and practical manual DSA implementation while keeping source modular and data persistent.

## References

- ISO C++17 Standard
- GCC/G++ MinGW-w64 documentation
- Microsoft Visual Studio Code C++ documentation
- Git and GitHub documentation
