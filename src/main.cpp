#include "ParkingSystem.h"

#include <iostream>
#include <limits>
#include <string>

namespace
{
    void printHeader()
    {
        std::cout << "\n========================================\n";
        std::cout << "  SMART PARKING MANAGEMENT SYSTEM\n";
        std::cout << "========================================\n";
    }

    void printMenu()
    {
        std::cout << "\n1. Park a vehicle\n";
        std::cout << "2. Exit a vehicle\n";
        std::cout << "3. Search vehicle\n";
        std::cout << "4. Display parked vehicles\n";
        std::cout << "5. Display parking slots\n";
        std::cout << "6. Display waiting queue\n";
        std::cout << "7. Display parking history\n";
        std::cout << "8. Sort parked vehicles by registration\n";
        std::cout << "9. Sort parked vehicles by parking time\n";
        std::cout << "10. Display statistics\n";
        std::cout << "11. Save records\n";
        std::cout << "0. Exit application\n";
        std::cout << "Choose an option: ";
    }

    std::string readLine(const std::string &prompt)
    {
        std::string value;
        std::cout << prompt;
        std::getline(std::cin, value);
        if (value.empty())
        {
            while (value.empty() && std::cin)
            {
                std::cout << "Input cannot be empty. " << prompt;
                std::getline(std::cin, value);
            }
        }
        return value;
    }

    int readMenuChoice()
    {
        int choice;
        while (!(std::cin >> choice))
        {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input. Enter a number from the menu: ";
        }
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return choice;
    }
}

int main()
{
    ParkingSystem parking(10);

    while (true)
    {
        printHeader();
        printMenu();
        int choice = readMenuChoice();

        if (choice == 0)
        {
            parking.saveToFile();
            std::cout << "Records saved. Thank you for using the system.\n";
            break;
        }

        switch (choice)
        {
        case 1:
        {
            std::string registration = readLine("Registration number: ");
            std::string owner = readLine("Owner name: ");
            std::string type = readLine("Vehicle type (Car/Bike/Truck): ");
            if (parking.isDuplicateRegistration(registration))
            {
                std::cout << "Error: that registration is already parked or waiting.\n";
            }
            else if (!parking.parkVehicle(registration, owner, type))
            {
                std::cout << "Parking is full. Vehicle added to the waiting queue.\n";
            }
            else
            {
                std::cout << "Vehicle parked successfully.\n";
                parking.displayParkedVehicles();
            }
            break;
        }
        case 2:
        {
            std::string registration = readLine("Registration number to exit: ");
            if (!parking.exitVehicle(registration))
                std::cout << "Error: vehicle was not found.\n";
            break;
        }
        case 3:
        {
            std::string registration = readLine("Registration number to search: ");
            ParkedNode *vehicle = parking.searchVehicle(registration);
            if (vehicle == nullptr)
            {
                std::cout << "Vehicle not found.\n";
            }
            else
            {
                std::cout << "Found: " << vehicle->vehicle.registration
                          << " | Owner: " << vehicle->vehicle.ownerName
                          << " | Type: " << vehicle->vehicle.vehicleType
                          << " | Slot: " << vehicle->vehicle.slotNumber << "\n";
            }
            break;
        }
        case 4:
            parking.displayParkedVehicles();
            break;
        case 5:
            parking.displaySlots();
            break;
        case 6:
            parking.displayWaitingQueue();
            break;
        case 7:
            parking.displayHistory();
            break;
        case 8:
            parking.sortParkedVehiclesByRegistration();
            parking.saveToFile();
            std::cout << "Parked vehicles sorted by registration number.\n";
            parking.displayParkedVehicles();
            break;
        case 9:
            parking.sortParkedVehiclesByParkingTime();
            parking.saveToFile();
            std::cout << "Parked vehicles sorted by parking time (earliest first).\n";
            parking.displayParkedVehicles();
            break;
        case 10:
            parking.displayStatistics();
            break;
        case 11:
            parking.saveToFile();
            std::cout << "Records saved successfully.\n";
            break;
        default:
            std::cout << "Invalid menu option.\n";
            break;
        }
    }
    return 0;
}
