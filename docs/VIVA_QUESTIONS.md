# Viva Questions and Answers

## 1. Why does this project use a singly linked list?

It stores parked vehicles dynamically and allows insertion and deletion without preallocating a fixed number of nodes.

## 2. Why is an array used for parking slots?

Slots have fixed positions and array indexing is suitable for fast direct slot inspection.

## 3. How does the waiting queue work?

It is manually implemented with `waitingHead` and `waitingTail`. New vehicles enter at the tail and the oldest vehicle leaves at the head.

## 4. What is the advantage of FIFO?

It ensures that overflow vehicles receive the first available slot in their arrival order.

## 5. How is vehicle history implemented?

With a manually linked stack. Every exit pushes a `HistoryNode` onto `historyHead`.

## 6. What is the linear-search complexity?

The worst case is O(N), and the space complexity is O(1).

## 7. How does sorting work?

It uses selection sort on the parked linked list and compares registration strings or entry timestamps.

## 8. What is sorting complexity?

O(N^2) time and O(1) additional space.

## 9. How are duplicate registrations prevented?

The registration is normalized to uppercase and compared against every parked and waiting record.

## 10. How is a free slot found?

The slot array is scanned from slot 1 upward for the first element whose occupied flag is false.

## 11. How is persistence implemented?

Records are serialized into `data/parking_records.txt` and parsed on startup.

## 12. How is parking fee calculated?

The project rounds the duration upward to whole hours. The first hour is Rs. 50 and each additional hour is Rs. 30.

## 13. What happens to a waiting vehicle after exit?

The exit removes the vehicle, frees the slot, dequeues the waiting head, and parks it in the freed slot.

## 14. What happens if memory allocation fails?

The linked-node creation uses `new (std::nothrow)`. The function rejects the operation instead of crashing.

## 15. What are this project's limitations?

It uses a local text file, console UI, fixed slot array, and one application process.
