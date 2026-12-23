# Test Cases and Execution Status

## Current Build Status

- CMake configured the project and compiled/linked the native GUI, localhost web server, DSA test executable, and SQLite test executable.
- `node --check web/app.js` passed.
- Starting the new application was **blocked**, not passed: Windows reported `An Application Control policy has blocked this file`. The HTTP API probe consequently could not connect.
- Browser rendering, API actions, CTest, and clean-machine tests have not run.
- A prior, pre-Qt CLI baseline ran 21 checks successfully. That result predates the current DSA additions and does not count as validation of this Qt/SQLite version.

Do not treat a successful compile or JavaScript syntax check as successful runtime validation.

## Localhost Web Interface Checks

| ID | Check | Expected result | Actual result in this environment | Status |
|---|---|---|---|---|
| WEB-01 | Start application | Browser opens `http://127.0.0.1:8080` | Application Control blocked the executable before server startup | Blocked |
| WEB-02 | Read dashboard state | Local API returns SQLite-backed parking state | Server did not start | Blocked |
| WEB-03 | Register vehicle | Vehicle is parked or queued and saved | Server did not start | Blocked |
| WEB-04 | Exit and FCFS promotion | Fee is recorded and first waiting vehicle receives the slot | Server did not start | Blocked |
| WEB-05 | Restart persistence | Local SQLite records reload in browser | Server did not start | Blocked |
| WEB-06 | Cross-origin request rejection | Non-local Host/Origin is rejected | Server did not start | Blocked |

## DSA Test Suite (`tests/test_parking.cpp`)

| ID | Test | Input / setup | Expected result | Actual result in this environment | Status |
|---|---|---|---|---|---|
| DSA-01 | Empty initialization | Fresh capacity-2 system | Zero parked vehicles | Executable blocked before tests ran | Blocked |
| DSA-02 | Successful park | BCA-101 / Aarav / Car | Assigned a slot | Executable blocked before tests ran | Blocked |
| DSA-03 | Second park | BCA-102 / Diya / Bike | Second vehicle parked | Executable blocked before tests ran | Blocked |
| DSA-04 | Full capacity | Fill two slots | Parked count is two | Executable blocked before tests ran | Blocked |
| DSA-05 | Enqueue overflow | Add BCA-103 while full | One queue node appended | Executable blocked before tests ran | Blocked |
| DSA-06 | Exit active vehicle | Exit BCA-101 | Vehicle removed and history pushed | Executable blocked before tests ran | Blocked |
| DSA-07 | FCFS promotion | Queue contains BCA-103 | BCA-103 gets freed slot | Executable blocked before tests ran | Blocked |
| DSA-07b | Queue after promotion | Inspect queue after BCA-103 promotion | Queue is empty | Executable blocked before tests ran | Blocked |
| DSA-08 | Linear search | Search BCA-103 | Parked record found | Executable blocked before tests ran | Blocked |
| DSA-09 | Hash search | Search lowercase bca-103 | Same active record found | Executable blocked before tests ran | Blocked |
| DSA-10 | Parked count | After automatic promotion | Count remains two | Executable blocked before tests ran | Blocked |
| DSA-11 | Duplicate rejection | Park BCA-103 again | Duplicate rejected | Executable blocked before tests ran | Blocked |
| DSA-12 | Invalid registration | Empty registration | Input rejected | Executable blocked before tests ran | Blocked |
| DSA-13 | Missing linear search | Search NO-SUCH | No result | Executable blocked before tests ran | Blocked |
| DSA-14 | Merge Sort by registration | Sort BCA-103 and BCA-102 | Linked order is ascending | Executable blocked before tests ran | Blocked |
| DSA-15 | Hash after sort | Search with surrounding spaces | Existing hash entry found | Executable blocked before tests ran | Blocked |
| DSA-16 | First-hour fee | One hour elapsed | Rs. 50 default fee | Executable blocked before tests ran | Blocked |
| DSA-17 | Two-hour fee | Two hours elapsed | Rs. 80 default fee | Executable blocked before tests ran | Blocked |
| DSA-18 | History stack | One exit | One history node at stack head | Executable blocked before tests ran | Blocked |
| DSA-19 | Empty history | Fresh in-memory system | Zero history records | Executable blocked before tests ran | Blocked |
| DSA-20 | Graph BFS | Only reachable zone 5 is available | Zone 5 returned | Executable blocked before tests ran | Blocked |
| DSA-21 | Invalid graph start | Start at -1 | Returns no zone | Executable blocked before tests ran | Blocked |
| DSA-22 | Historical estimate | One prior session overlaps 09:00 | 90% availability, one sample day | Executable blocked before tests ran | Blocked |
| DSA-23 | Capacity increase | Full 2-slot lot with one waiting car; increase to 3 | Waiting head is promoted | Executable blocked before tests ran | Blocked |
| DSA-24 | Capacity reduction | Attempt shrink below occupied slot number | Change rejected | Executable blocked before tests ran | Blocked |
| DSA-25 | Update active vehicle | Change owner/category of EDIT-1 | Linked record updates | Executable blocked before tests ran | Blocked |
| DSA-26 | Configure rates | First/additional rate 75/25 and 2-hour duration | Rs. 100 fee | Executable blocked before tests ran | Blocked |
| DSA-27 | Reject invalid rate | Set first-hour rate to -1 | Rate update rejected | Executable blocked before tests ran | Blocked |

The DSA test program contains 28 assertions. One queue-state assertion is listed as DSA-07b to keep the promotion and queue-drained checks explicit.

## SQLite Test Suite (`tests/test_database.cpp`)

| ID | Test | Expected result | Actual result in this environment | Status |
|---|---|---|---|---|
| DB-01 | Temporary test directory | Directory is ready | Executable blocked before tests ran | Blocked |
| DB-02 | Open QSQLITE database | Connection opens | Executable blocked before tests ran | Blocked |
| DB-03 | Create schema | Tables/indexes/settings created | Executable blocked before tests ran | Blocked |
| DB-04 | Park current records | Two records accepted | Executable blocked before tests ran | Blocked |
| DB-05 | Overflow queue | Third registration queued | Executable blocked before tests ran | Blocked |
| DB-06 | Exit and queue promotion | History saved and waiting vehicle promoted | Executable blocked before tests ran | Blocked |
| DB-07 | Snapshot commit | Transaction commits | Executable blocked before tests ran | Blocked |
| DB-08 | Restart restore | Active, queue, and history state restored | Executable blocked before tests ran | Blocked |
| DB-09 | Hash rebuild | Restored active registration searchable by hash | Executable blocked before tests ran | Blocked |
| DB-10 | Rate settings | First/additional rates survive restart | Executable blocked before tests ran | Blocked |

## Manual GUI Tests Still Required

After running on a machine that allows the locally built program, verify all these and record the actual output:

1. Park a car, then a motorcycle; confirm two distinct slot cards turn red.
2. Fill the configured capacity; park another registration; confirm it appears in the queue.
3. Exit a parked registration; verify receipt, fee, and first-in-first-out slot reassignment.
4. Search and update an active vehicle; check the table and search dialog.
5. Sort by each of registration, entry time, and slot, then search again to confirm the hash index.
6. Change capacity and rates, close the app, restart, and check settings persistence.
7. Check daily and monthly revenue rows and history filtering.
8. Check the historical availability estimate after enough completed sessions exist.
9. Run the release package on a clean Windows 11 PC without Qt or VS Code installed.
