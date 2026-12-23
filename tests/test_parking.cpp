#include "ParkingSystem.h"
#include "DSA/ParkingGraph.h"

#include <ctime>
#include <iostream>
#include <string>

namespace
{
    int passed = 0;
    int failed = 0;

    void check(bool condition, const std::string &testName)
    {
        if (condition)
        {
            ++passed;
            std::cout << "[PASS] " << testName << "\n";
        }
        else
        {
            ++failed;
            std::cout << "[FAIL] " << testName << "\n";
        }
    }

}

int main()
{
    ParkingSystem parking(2);
    check(parking.parkedCount() == 0, "Fresh system starts with no parked vehicles");

    check(parking.parkVehicle("BCA-101", "Aarav", "Car"),
          "TC01 successful vehicle parking");
    check(parking.parkVehicle("BCA-102", "Diya", "Bike"),
          "TC02 second parking slot");
    check(parking.parkedCount() == 2, "TC03 parked count reaches capacity");

    check(!parking.parkVehicle("BCA-103", "Kabir", "Car"),
          "TC04 full parking adds vehicle to waiting queue");
    check(parking.waitingCount() == 1, "TC05 waiting queue contains one vehicle");

    check(parking.exitVehicle("BCA-101"), "TC06 vehicle exits successfully");
    check(parking.waitingCount() == 0,
          "TC07 freed slot automatically assigns waiting vehicle");
    check(parking.searchVehicle("BCA-103") != nullptr,
          "TC08 waiting vehicle becomes parked");
    check(parking.searchVehicleHashed("bca-103") != nullptr,
          "TC08b hash-table lookup is case-insensitive");
    check(parking.parkedCount() == 2, "TC09 parking count remains at two");

    check(!parking.parkVehicle("BCA-103", "Kabir", "Car"),
          "TC10 duplicate parked registration is rejected");
    check(!parking.parkVehicle("", "No Name", "Car"),
          "TC11 invalid empty registration is rejected");
    check(parking.searchVehicle("NO-SUCH") == nullptr,
          "TC12 linear search handles missing registration");

    parking.sortParkedVehiclesByRegistration();
    ParkedNode *first = parking.parkedVehicles();
    check(first != nullptr && first->vehicle.registration == "BCA-102" &&
              first->next != nullptr && first->next->vehicle.registration == "BCA-103",
          "TC13 linked-list merge sort orders registrations");
    check(parking.searchVehicleHashed(" bca-102 ") != nullptr,
          "TC13b hash index remains valid after merge sorting");

    std::time_t now = std::time(nullptr);
    check(parking.calculateFee(now - 3600, now) == 50,
          "TC14 one-hour parking fee is Rs. 50");
    check(parking.calculateFee(now - 7200, now) == 80,
          "TC15 two-hour parking fee is Rs. 80");
    check(parking.historyCount() == 1,
          "TC16 one exit is stored in history stack");

    ParkingSystem emptyHistory(2);
    check(emptyHistory.historyCount() == 0,
          "TC20 empty history is handled correctly");

    ParkingGraph graph;
    bool availableZones[ParkingGraph::MAX_ZONES] = {};
    availableZones[5] = true;
    check(graph.nearestAvailableZone(0, availableZones) == 5,
          "TC21 graph BFS finds a reachable available zone");
    check(graph.nearestAvailableZone(-1, availableZones) == -1,
          "TC22 graph rejects an invalid starting zone");

    ParkingSystem prediction(10);
    std::time_t nowForPrediction = std::time(nullptr);
    std::tm yesterdayAtNine = *std::localtime(&nowForPrediction);
    yesterdayAtNine.tm_mday -= 1;
    yesterdayAtNine.tm_hour = 9;
    yesterdayAtNine.tm_min = 0;
    yesterdayAtNine.tm_sec = 0;
    yesterdayAtNine.tm_isdst = -1;
    std::time_t historicalEntry = std::mktime(&yesterdayAtNine);
    std::tm yesterdayAtTen = yesterdayAtNine;
    yesterdayAtTen.tm_hour = 10;
    std::time_t historicalExit = std::mktime(&yesterdayAtTen);
    prediction.restoreHistoryRecord("PRED-1", "Test Owner", "Car", 1,
                                    historicalEntry, historicalExit, 50);
    double predictedAvailability = 0.0;
    int predictionSamples = 0;
    check(prediction.predictAvailabilityForHour(9, predictedAvailability,
                                                predictionSamples) &&
              predictionSamples == 1 && predictedAvailability == 90.0,
          "TC23 historical availability estimate uses completed sessions");

    ParkingSystem capacityChange(2);
    capacityChange.parkVehicle("CAP-1", "One", "Car");
    capacityChange.parkVehicle("CAP-2", "Two", "Car");
    capacityChange.parkVehicle("CAP-3", "Three", "Car");
    check(capacityChange.setCapacity(3) &&
              capacityChange.waitingCount() == 0 &&
              capacityChange.searchVehicleHashed("CAP-3") != nullptr,
          "TC24 capacity increase promotes the waiting queue head");
    check(!capacityChange.setCapacity(2),
          "TC25 capacity cannot shrink past an occupied slot");

    ParkingSystem editable(1);
    editable.parkVehicle("EDIT-1", "Original", "Car");
    check(editable.updateVehicle("EDIT-1", "Updated Owner", "Motorcycle") &&
              editable.searchVehicleHashed("EDIT-1")->vehicle.ownerName == "Updated Owner",
          "TC26 active vehicle details can be updated");
    check(editable.setFeeRates(75, 25) &&
              editable.calculateFee(now - 7200, now) == 100,
          "TC27 configured hourly rates affect billing");
    check(!editable.setFeeRates(-1, 25),
          "TC28 negative parking rates are rejected");

    std::cout << "\nTest summary: " << passed << " passed, "
              << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
