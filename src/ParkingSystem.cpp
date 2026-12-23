#include "ParkingSystem.h"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <functional>
#include <cctype>
#include <direct.h>

namespace
{
    const long long FIRST_HOUR_FEE = 50;
    const long long EXTRA_HOUR_FEE = 30;
}

ParkingSystem::ParkingSystem(int configuredSlotCount, const std::string &configuredDataFile)
    : slotCount(configuredSlotCount),
      parkedHead(nullptr),
      waitingHead(nullptr),
      waitingTail(nullptr),
      historyHead(nullptr),
      dataFile(configuredDataFile)
{
    if (slotCount < 1)
        slotCount = 1;
    if (slotCount > MAX_SLOTS)
        slotCount = MAX_SLOTS;

    for (int i = 0; i < slotCount; ++i)
    {
        slots[i].slotNumber = i + 1;
        slots[i].occupied = false;
    }
    loadFromFile();
}

ParkingSystem::~ParkingSystem()
{
    while (parkedHead)
    {
        ParkedNode *oldNode = parkedHead;
        parkedHead = parkedHead->next;
        delete oldNode;
    }
    while (waitingHead)
    {
        WaitingNode *oldNode = waitingHead;
        waitingHead = waitingHead->next;
        delete oldNode;
    }
    while (historyHead)
    {
        HistoryNode *oldNode = historyHead;
        historyHead = historyHead->next;
        delete oldNode;
    }
}

std::string ParkingSystem::trim(const std::string &text)
{
    std::size_t first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos)
        return "";
    std::size_t last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

std::string ParkingSystem::toUpper(const std::string &text)
{
    std::string result = trim(text);
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char character) { return static_cast<char>(std::toupper(character)); });
    return result;
}

std::string ParkingSystem::formatTime(std::time_t value)
{
    char buffer[64];
    std::tm *localTime = std::localtime(&value);
    if (localTime == nullptr)
        return "Unknown";
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", localTime);
    return std::string(buffer);
}

std::string ParkingSystem::escapeField(const std::string &text)
{
    std::string escaped;
    for (std::size_t i = 0; i < text.size(); ++i)
    {
        if (text[i] == '|')
            escaped += "\\p";
        else if (text[i] == '\\')
            escaped += "\\\\";
        else
            escaped += text[i];
    }
    return escaped;
}

std::string ParkingSystem::unescapeField(const std::string &text)
{
    std::string result;
    for (std::size_t i = 0; i < text.size(); ++i)
    {
        if (text[i] == '\\' && i + 1 < text.size())
        {
            char next = text[i + 1];
            if (next == 'p')
            {
                result += '|';
                ++i;
            }
            else if (next == '\\')
            {
                result += '\\';
                ++i;
            }
            else
                result += text[i];
        }
        else
        {
            result += text[i];
        }
    }
    return result;
}

int ParkingSystem::findAvailableSlot() const
{
    for (int i = 0; i < slotCount; ++i)
    {
        if (!slots[i].occupied)
            return slots[i].slotNumber;
    }
    return -1;
}

void ParkingSystem::occupySlot(int slotNumber)
{
    for (int i = 0; i < slotCount; ++i)
    {
        if (slots[i].slotNumber == slotNumber)
        {
            slots[i].occupied = true;
            return;
        }
    }
}

void ParkingSystem::freeSlot(int slotNumber)
{
    for (int i = 0; i < slotCount; ++i)
    {
        if (slots[i].slotNumber == slotNumber)
        {
            slots[i].occupied = false;
            return;
        }
    }
}

bool ParkingSystem::isDuplicateRegistration(const std::string &registration) const
{
    std::string normalized = toUpper(registration);

    for (ParkedNode *node = parkedHead; node != nullptr; node = node->next)
    {
        if (toUpper(node->vehicle.registration) == normalized)
            return true;
    }
    for (WaitingNode *node = waitingHead; node != nullptr; node = node->next)
    {
        if (toUpper(node->registration) == normalized)
            return true;
    }
    return false;
}

bool ParkingSystem::parkVehicle(const std::string &registration,
                                const std::string &ownerName,
                                const std::string &vehicleType)
{
    std::string cleanRegistration = toUpper(registration);
    std::string cleanOwner = trim(ownerName);
    std::string cleanType = trim(vehicleType);

    if (cleanRegistration.empty() || cleanOwner.empty() || cleanType.empty())
        return false;
    if (isDuplicateRegistration(cleanRegistration))
        return false;

    int slotNumber = findAvailableSlot();
    if (slotNumber == -1)
    {
        addWaitingVehicle(cleanRegistration, cleanOwner, cleanType);
        saveToFile();
        return false;
    }

    ParkedNode *newNode = new (std::nothrow) ParkedNode;
    if (newNode == nullptr)
        return false;

    newNode->vehicle.registration = cleanRegistration;
    newNode->vehicle.ownerName = cleanOwner;
    newNode->vehicle.vehicleType = cleanType;
    newNode->vehicle.slotNumber = slotNumber;
    newNode->vehicle.entryTime = std::time(nullptr);
    newNode->next = parkedHead;
    parkedHead = newNode;
    occupySlot(slotNumber);
    saveToFile();
    return true;
}

void ParkingSystem::addWaitingVehicle(const std::string &registration,
                                      const std::string &ownerName,
                                      const std::string &vehicleType)
{
    WaitingNode *newNode = new (std::nothrow) WaitingNode;
    if (newNode == nullptr)
        return;

    newNode->registration = registration;
    newNode->ownerName = ownerName;
    newNode->vehicleType = vehicleType;
    newNode->next = nullptr;

    if (waitingTail == nullptr)
        waitingHead = waitingTail = newNode;
    else
    {
        waitingTail->next = newNode;
        waitingTail = newNode;
    }
}

void ParkingSystem::processWaitingQueue()
{
    while (waitingHead != nullptr)
    {
        int availableSlot = findAvailableSlot();
        if (availableSlot == -1)
            break;

        WaitingNode *first = waitingHead;
        waitingHead = waitingHead->next;
        if (waitingHead == nullptr)
            waitingTail = nullptr;

        ParkedNode *newNode = new (std::nothrow) ParkedNode;
        if (newNode == nullptr)
        {
            first->next = waitingHead;
            waitingHead = first;
            if (waitingTail == nullptr)
                waitingTail = first;
            waitingTail = waitingTail;
            while (waitingTail != nullptr && waitingTail->next != nullptr)
                waitingTail = waitingTail->next;
            break;
        }

        newNode->vehicle.registration = first->registration;
        newNode->vehicle.ownerName = first->ownerName;
        newNode->vehicle.vehicleType = first->vehicleType;
        newNode->vehicle.slotNumber = availableSlot;
        newNode->vehicle.entryTime = std::time(nullptr);
        newNode->next = parkedHead;
        parkedHead = newNode;
        occupySlot(availableSlot);
        delete first;

        std::cout << "Queue processed: " << newNode->vehicle.registration
                  << " assigned to slot " << availableSlot << ".\n";
    }
}

ParkedNode *ParkingSystem::searchVehicle(const std::string &registration) const
{
    std::string normalized = toUpper(registration);
    for (ParkedNode *node = parkedHead; node != nullptr; node = node->next)
    {
        if (toUpper(node->vehicle.registration) == normalized)
            return node;
    }
    return nullptr;
}

void ParkingSystem::removeParkedNode(ParkedNode *node)
{
    if (node == nullptr)
        return;

    if (parkedHead == node)
    {
        parkedHead = node->next;
    }
    else
    {
        ParkedNode *current = parkedHead;
        while (current != nullptr && current->next != node)
            current = current->next;
        if (current != nullptr)
            current->next = node->next;
    }
    delete node;
}

long long ParkingSystem::calculateFee(std::time_t entryTime, std::time_t exitTime) const
{
    double seconds = std::difftime(exitTime, entryTime);
    if (seconds < 0)
        seconds = 0;

    long long hours = static_cast<long long>((seconds + 3599.0) / 3600.0);
    if (hours < 1)
        hours = 1;
    if (hours == 1)
        return FIRST_HOUR_FEE;
    return FIRST_HOUR_FEE + (hours - 1) * EXTRA_HOUR_FEE;
}

bool ParkingSystem::exitVehicle(const std::string &registration)
{
    std::string normalized = toUpper(registration);
    ParkedNode *node = searchVehicle(normalized);
    if (node == nullptr)
        return false;

    std::time_t exitTime = std::time(nullptr);
    long long fee = calculateFee(node->vehicle.entryTime, exitTime);

    HistoryNode *history = new (std::nothrow) HistoryNode;
    if (history == nullptr)
        return false;

    history->registration = node->vehicle.registration;
    history->ownerName = node->vehicle.ownerName;
    history->vehicleType = node->vehicle.vehicleType;
    history->slotNumber = node->vehicle.slotNumber;
    history->entryTime = node->vehicle.entryTime;
    history->exitTime = exitTime;
    history->fee = fee;
    history->next = historyHead;
    historyHead = history;

    freeSlot(node->vehicle.slotNumber);
    removeParkedNode(node);
    processWaitingQueue();
    saveToFile();

    std::cout << "Exit complete. Fee: Rs. " << fee << "\n";
    return true;
}

void ParkingSystem::displayParkedVehicles() const
{
    std::cout << "\n--- Parked Vehicles ---\n";
    if (parkedHead == nullptr)
    {
        std::cout << "No vehicles are currently parked.\n";
        return;
    }

    std::cout << std::left << std::setw(12) << "Reg No."
              << std::setw(18) << "Owner"
              << std::setw(12) << "Type"
              << std::setw(8) << "Slot"
              << "Entry Time\n";
    for (ParkedNode *node = parkedHead; node != nullptr; node = node->next)
    {
        std::cout << std::left << std::setw(12) << node->vehicle.registration
                  << std::setw(18) << node->vehicle.ownerName
                  << std::setw(12) << node->vehicle.vehicleType
                  << std::setw(8) << node->vehicle.slotNumber
                  << formatTime(node->vehicle.entryTime) << "\n";
    }
}

void ParkingSystem::displaySlots() const
{
    std::cout << "\n--- Parking Slots ---\n";
    for (int i = 0; i < slotCount; ++i)
    {
        std::string status = slots[i].occupied ? "Occupied" : "Available";
        std::cout << "Slot " << std::setw(2) << slots[i].slotNumber
                  << ": " << status << "\n";
    }
}

void ParkingSystem::displayWaitingQueue() const
{
    std::cout << "\n--- Waiting Queue ---\n";
    if (waitingHead == nullptr)
    {
        std::cout << "Waiting queue is empty.\n";
        return;
    }

    int position = 1;
    for (WaitingNode *node = waitingHead; node != nullptr; node = node->next)
    {
        std::cout << position++ << ". " << node->registration
                  << " | " << node->ownerName
                  << " | " << node->vehicleType << "\n";
    }
}

void ParkingSystem::displayHistory() const
{
    std::cout << "\n--- Parking History (Newest First) ---\n";
    if (historyHead == nullptr)
    {
        std::cout << "No parking exits have been recorded.\n";
        return;
    }

    for (HistoryNode *node = historyHead; node != nullptr; node = node->next)
    {
        std::cout << node->registration << " | Slot " << node->slotNumber
                  << " | Entry: " << formatTime(node->entryTime)
                  << " | Exit: " << formatTime(node->exitTime)
                  << " | Fee: Rs. " << node->fee << "\n";
    }
}

void ParkingSystem::sortParkedVehiclesByRegistration()
{
    if (parkedHead == nullptr || parkedHead->next == nullptr)
        return;

    for (ParkedNode *i = parkedHead; i != nullptr; i = i->next)
    {
        ParkedNode *minimum = i;
        for (ParkedNode *j = i->next; j != nullptr; j = j->next)
        {
            if (toUpper(j->vehicle.registration) < toUpper(minimum->vehicle.registration))
                minimum = j;
        }
        if (minimum != i)
            std::swap(i->vehicle, minimum->vehicle);
    }
}

void ParkingSystem::sortParkedVehiclesByParkingTime()
{
    if (parkedHead == nullptr || parkedHead->next == nullptr)
        return;

    for (ParkedNode *i = parkedHead; i != nullptr; i = i->next)
    {
        ParkedNode *earliest = i;
        for (ParkedNode *j = i->next; j != nullptr; j = j->next)
        {
            if (j->vehicle.entryTime < earliest->vehicle.entryTime)
                earliest = j;
        }
        if (earliest != i)
            std::swap(i->vehicle, earliest->vehicle);
    }
}

int ParkingSystem::parkedCount() const
{
    int count = 0;
    for (ParkedNode *node = parkedHead; node != nullptr; node = node->next)
        ++count;
    return count;
}

int ParkingSystem::waitingCount() const
{
    int count = 0;
    for (WaitingNode *node = waitingHead; node != nullptr; node = node->next)
        ++count;
    return count;
}

int ParkingSystem::historyCount() const
{
    int count = 0;
    for (HistoryNode *node = historyHead; node != nullptr; node = node->next)
        ++count;
    return count;
}

int ParkingSystem::availableSlotCount() const
{
    int count = 0;
    for (int i = 0; i < slotCount; ++i)
        if (!slots[i].occupied)
            ++count;
    return count;
}

void ParkingSystem::displayStatistics() const
{
    long long revenue = 0;
    for (HistoryNode *node = historyHead; node != nullptr; node = node->next)
        revenue += node->fee;

    std::cout << "\n--- Parking Statistics ---\n";
    std::cout << "Total slots: " << slotCount << "\n";
    std::cout << "Occupied slots: " << parkedCount() << "\n";
    std::cout << "Available slots: " << availableSlotCount() << "\n";
    std::cout << "Waiting vehicles: " << waitingCount() << "\n";
    std::cout << "Completed parking records: " << historyCount() << "\n";
    std::cout << "Total revenue: Rs. " << revenue << "\n";
}

void ParkingSystem::saveToFile() const
{
    std::size_t slash = dataFile.find_last_of("/\\");
    if (slash != std::string::npos)
    {
        std::string directory = dataFile.substr(0, slash);
        _mkdir(directory.c_str());
    }

    std::ofstream output(dataFile.c_str());
    if (!output)
    {
        std::cerr << "Error: cannot open " << dataFile << " for saving.\n";
        return;
    }

    for (ParkedNode *node = parkedHead; node != nullptr; node = node->next)
    {
        output << "P|" << escapeField(node->vehicle.registration) << "|"
               << escapeField(node->vehicle.ownerName) << "|"
               << escapeField(node->vehicle.vehicleType) << "|"
               << node->vehicle.slotNumber << "|" << node->vehicle.entryTime << "\n";
    }
    for (WaitingNode *node = waitingHead; node != nullptr; node = node->next)
    {
        output << "W|" << escapeField(node->registration) << "|"
               << escapeField(node->ownerName) << "|"
               << escapeField(node->vehicleType) << "\n";
    }

    std::function<void(HistoryNode *)> writeHistory = [&](HistoryNode *node)
    {
        if (node == nullptr)
            return;
        writeHistory(node->next);
        output << "H|" << escapeField(node->registration) << "|"
               << escapeField(node->ownerName) << "|"
               << escapeField(node->vehicleType) << "|"
               << node->slotNumber << "|" << node->entryTime << "|"
               << node->exitTime << "|" << node->fee << "\n";
    };
    writeHistory(historyHead);
}

bool ParkingSystem::loadFromFile()
{
    std::ifstream input(dataFile.c_str());
    if (!input)
        return false;

    std::string line;
    while (std::getline(input, line))
    {
        std::string fields[8];
        int fieldCount = 0;
        std::string current;
        bool escaped = false;
        for (std::size_t i = 0; i < line.size(); ++i)
        {
            if (line[i] == '\\' && i + 1 < line.size() && !escaped)
            {
                escaped = true;
                current += line[i];
            }
            else if (line[i] == '|' && !escaped)
            {
                if (fieldCount < 8)
                    fields[fieldCount++] = current;
                current.clear();
                escaped = false;
            }
            else
            {
                current += line[i];
                escaped = false;
            }
        }
        if (fieldCount < 8)
            fields[fieldCount++] = current;

        if (fieldCount == 0)
            continue;

        if (fields[0] == "P" && fieldCount >= 6)
        {
            std::string registration = unescapeField(fields[1]);
            std::string owner = unescapeField(fields[2]);
            std::string type = unescapeField(fields[3]);
            int slot = 0;
            std::time_t entryTime = 0;
            std::stringstream slotStream(fields[4]);
            std::stringstream timeStream(fields[5]);
            slotStream >> slot;
            timeStream >> entryTime;
            if (slot >= 1 && slot <= slotCount && !isDuplicateRegistration(registration))
            {
                bool slotAvailable = true;
                for (int i = 0; i < slotCount; ++i)
                    if (slots[i].slotNumber == slot && slots[i].occupied)
                        slotAvailable = false;
                if (slotAvailable)
                {
                    ParkedNode *node = new (std::nothrow) ParkedNode;
                    if (node != nullptr)
                    {
                        node->vehicle.registration = toUpper(registration);
                        node->vehicle.ownerName = owner;
                        node->vehicle.vehicleType = type;
                        node->vehicle.slotNumber = slot;
                        node->vehicle.entryTime = entryTime;
                        node->next = parkedHead;
                        parkedHead = node;
                        occupySlot(slot);
                    }
                }
            }
        }
        else if (fields[0] == "W" && fieldCount >= 4)
        {
            std::string registration = unescapeField(fields[1]);
            std::string owner = unescapeField(fields[2]);
            std::string type = unescapeField(fields[3]);
            if (!registration.empty() && !isDuplicateRegistration(registration))
                addWaitingVehicle(toUpper(registration), owner, type);
        }
        else if (fields[0] == "H" && fieldCount >= 8)
        {
            HistoryNode *node = new (std::nothrow) HistoryNode;
            if (node != nullptr)
            {
                node->registration = unescapeField(fields[1]);
                node->ownerName = unescapeField(fields[2]);
                node->vehicleType = unescapeField(fields[3]);
                std::stringstream slotStream(fields[4]);
                std::stringstream entryStream(fields[5]);
                std::stringstream exitStream(fields[6]);
                std::stringstream feeStream(fields[7]);
                slotStream >> node->slotNumber;
                entryStream >> node->entryTime;
                exitStream >> node->exitTime;
                feeStream >> node->fee;
                node->next = historyHead;
                historyHead = node;
            }
        }
    }
    return true;
}
