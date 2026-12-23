#include "ParkingSystem.h"

#include <cstdio>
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

    void removeTestFile()
    {
        std::remove("data/test_records.txt");
        std::remove("data/test_sort_records.txt");
    }
}

int main()
{
    removeTestFile();

    ParkingSystem parking(2, "data/test_records.txt");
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
    check(parking.parkedCount() == 2, "TC09 parking count remains at two");

    check(!parking.parkVehicle("BCA-103", "Kabir", "Car"),
          "TC10 duplicate parked registration is rejected");
    check(!parking.parkVehicle("", "No Name", "Car"),
          "TC11 invalid empty registration is rejected");
    check(parking.searchVehicle("NO-SUCH") == nullptr,
          "TC12 linear search handles missing registration");

    parking.sortParkedVehiclesByRegistration();
    ParkedNode *first = parking.searchVehicle("BCA-102");
    check(first != nullptr, "TC13 registration sorting preserves records");

    std::time_t now = std::time(nullptr);
    check(parking.calculateFee(now - 3600, now) == 50,
          "TC14 one-hour parking fee is Rs. 50");
    check(parking.calculateFee(now - 7200, now) == 80,
          "TC15 two-hour parking fee is Rs. 80");
    check(parking.historyCount() == 1,
          "TC16 one exit is stored in history stack");

    parking.saveToFile();
    ParkingSystem restored(2, "data/test_records.txt");
    check(restored.parkedCount() == parking.parkedCount(),
          "TC17 parked records load after restart");
    check(restored.waitingCount() == parking.waitingCount(),
          "TC18 waiting queue loads after restart");
    check(restored.historyCount() == parking.historyCount(),
          "TC19 history stack loads after restart");

    ParkingSystem emptyHistory(2, "data/test_sort_records.txt");
    check(emptyHistory.historyCount() == 0,
          "TC20 empty history is handled correctly");

    removeTestFile();
    std::cout << "\nTest summary: " << passed << " passed, "
              << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
