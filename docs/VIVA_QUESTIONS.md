# Viva Questions and Answers

## 1. Why use an array for parking slots?

The facility has a bounded capacity. The array stores slot state compactly and a linear scan can find the lowest-numbered free slot in O(S).

## 2. Why use a singly linked list for parked vehicles?

The active vehicle count changes at runtime. Linked nodes allow dynamic insertion and removal without a fixed vehicle-record array.

## 3. How does the FCFS queue work?

The custom queue appends at `waitingTail` and removes from `waitingHead`. Enqueue and dequeue are O(1).

## 4. How is history implemented?

Each completed exit allocates a `HistoryNode` and pushes it onto `historyHead`. The newest exit is first, matching LIFO stack behavior.

## 5. Why use a hash table as well as linear search?

Linear search is easy to explain and has O(N) worst-case time. The chained hash table accelerates normal registration lookup to average O(1). Both remain implemented.

## 6. How are hash collisions handled?

Each bucket points to a linked chain of entries. Keys in the same bucket are compared while traversing that chain.

## 7. What is the worst-case hash lookup complexity?

O(N), if many keys collide into one bucket. Average lookup is O(1) with a suitable hash distribution and low load factor.

## 8. Why use Merge Sort for the linked list?

Merge Sort runs in O(N log N) time and fits linked lists because it can merge by relinking nodes without requiring random access.

## 9. Does sorting break the hash table?

No. The sorting algorithm relinks existing `ParkedNode` objects rather than moving vehicle contents into other nodes. The index's node addresses remain valid.

## 10. How does the parking graph work?

Six zones are represented by an adjacency matrix. Breadth-first search visits neighbors by distance and returns the first available zone.

## 11. What is BFS complexity here?

O(V²) time with an adjacency matrix and O(V) auxiliary memory.

## 12. How is duplicate detection performed?

Registrations are trimmed and uppercased. The active hash table and waiting queue are both checked before accepting a new vehicle.

## 13. How is billing rounded?

Elapsed seconds are rounded up to whole hours. First-hour and additional-hour rates are configurable, with default values of Rs. 50 and Rs. 30.

## 14. How does automatic waiting-queue processing work?

After an exit frees a slot, the queue head is removed and a new active node is assigned to that slot.

## 15. What is stored in SQLite?

Vehicle details, slot state, active records, waiting positions, completed-history snapshots, and settings are stored in related tables.

## 16. Why use a partial unique index?

It guarantees that a registration can have at most one active parking record while still allowing multiple completed history records.

## 17. How are SQLite updates made durable?

The app writes a snapshot inside a database transaction and commits it. On failure it rolls back and reloads the last committed snapshot into memory.

## 18. Why persist history owner/category on the history row?

Those details represent the receipt at exit time. Later changes to a vehicle's current owner/category should not rewrite old history.

## 19. How does the hourly availability estimate work?

It checks historical completed sessions from the last 30 days against the selected hour, averages occupancy over observed days, and converts average occupancy to an availability percentage. It is a heuristic, not a guarantee.

## 20. What are the current limitations?

The application targets one local user, at most 20 spaces, and local SQLite. Windows Application Control blocked runtime validation of the generated binary here, so final browser and test execution must be repeated in an administrator-approved environment.
