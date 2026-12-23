# Test Cases

| ID | Scenario | Input | Expected Output | Actual Output | Status |
|---|---|---|---|---|---|
| TC01 | Successful parking | BCA-101, Aarav, Car | Vehicle parked and slot assigned | Vehicle parked | Pass |
| TC02 | Second parking | BCA-102, Diya, Bike | Vehicle parked in second slot | Vehicle parked | Pass |
| TC03 | Capacity check | Fill 2 slots | Parked count becomes 2 | Parked count 2 | Pass |
| TC04 | Full parking | BCA-103, Kabir, Car | Vehicle enters waiting queue | Waiting count 1 | Pass |
| TC05 | Waiting queue display | Add one waiting vehicle | Vehicle appears in queue | One waiting vehicle | Pass |
| TC06 | Vehicle exit | Exit BCA-101 | Vehicle removed and fee shown | Exit success, fee Rs. 50 | Pass |
| TC07 | Automatic reassignment | Exit while waiting exists | BCA-103 receives slot 1 | Queue processed | Pass |
| TC08 | Queue result search | Search BCA-103 | Vehicle is found | Vehicle found parked | Pass |
| TC09 | Capacity after reassignment | Reassign waiting vehicle | Two vehicles remain parked | Parked count 2 | Pass |
| TC10 | Duplicate parked registration | Park BCA-103 again | Duplicate rejected | Rejected | Pass |
| TC11 | Invalid input | Empty registration | Parking rejected | Rejected | Pass |
| TC12 | Missing search result | Search NO-SUCH | Vehicle not found | Not found | Pass |
| TC13 | Registration sorting | Sort parked records | Records remain valid | Search preserved record | Pass |
| TC14 | One-hour fee | Entry 3600 seconds earlier | Rs. 50 | Rs. 50 | Pass |
| TC15 | Two-hour fee | Entry 7200 seconds earlier | Rs. 80 | Rs. 80 | Pass |
| TC16 | History stack | Exit one vehicle | One history record | History count 1 | Pass |
| TC17 | Save and load parked records | Save then construct system | Parked count restored | Counts match | Pass |
| TC18 | Save and load waiting queue | Save then construct system | Waiting count restored | Counts match | Pass |
| TC19 | Save and load history | Save then construct system | History count restored | Counts match | Pass |
| TC20 | Empty history | Use fresh file | Empty history accepted | History count 0 | Pass |

The 21-check automated run reported 21 passed and 0 failed.
