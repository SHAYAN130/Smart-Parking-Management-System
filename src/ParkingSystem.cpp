#include "ParkingSystem.h"

#include <algorithm>
#include <iostream>
#include <iomanip>
#include <cctype>

ParkingSystem::ParkingSystem(int configuredSlotCount)
    : slotCount(configuredSlotCount),
      parkedHead(nullptr),
      waitingHead(nullptr),
      waitingTail(nullptr),
      historyHead(nullptr),
      hourlyFirstRate(50),
      hourlyAdditionalRate(30)
{
    if (slotCount < 1)
        slotCount = 1;
    if (slotCount > MAX_SLOTS)
        slotCount = MAX_SLOTS;

    for (int i = 0; i < slotCount; ++i)
    {
        slotData[i].slotNumber = i + 1;
        slotData[i].occupied = false;
    }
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

int ParkingSystem::findAvailableSlot() const
{
    for (int i = 0; i < slotCount; ++i)
    {
        if (!slotData[i].occupied)
            return slotData[i].slotNumber;
    }
    return -1;
}

void ParkingSystem::occupySlot(int slotNumber)
{
    for (int i = 0; i < slotCount; ++i)
    {
        if (slotData[i].slotNumber == slotNumber)
        {
            slotData[i].occupied = true;
            return;
        }
    }
}

void ParkingSystem::freeSlot(int slotNumber)
{
    for (int i = 0; i < slotCount; ++i)
    {
        if (slotData[i].slotNumber == slotNumber)
        {
            slotData[i].occupied = false;
            return;
        }
    }
}

bool ParkingSystem::isDuplicateRegistration(const std::string &registration) const
{
    std::string normalized = toUpper(registration);

    if (registrationIndex.find(normalized) != nullptr)
        return true;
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
    if (!registrationIndex.insert(cleanRegistration, newNode))
    {
        delete newNode;
        return false;
    }
    newNode->next = parkedHead;
    parkedHead = newNode;
    occupySlot(slotNumber);
    return true;
}

bool ParkingSystem::updateVehicle(const std::string &registration,
                                  const std::string &ownerName,
                                  const std::string &vehicleType)
{
    ParkedNode *vehicle = searchVehicleHashed(registration);
    if (vehicle == nullptr)
        return false;
    std::string cleanOwner = trim(ownerName);
    std::string cleanType = trim(vehicleType);
    if (cleanOwner.empty() || cleanType.empty())
        return false;
    vehicle->vehicle.ownerName = cleanOwner;
    vehicle->vehicle.vehicleType = cleanType;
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
        if (newNode == nullptr ||
            !registrationIndex.insert(first->registration, newNode))
        {
            delete newNode;
            first->next = waitingHead;
            waitingHead = first;
            if (waitingTail == nullptr)
                waitingTail = first;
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

ParkedNode *ParkingSystem::searchVehicleHashed(const std::string &registration) const
{
    return registrationIndex.find(registration);
}

void ParkingSystem::removeParkedNode(ParkedNode *node)
{
    if (node == nullptr)
        return;

    registrationIndex.remove(node->vehicle.registration);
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
        return hourlyFirstRate;
    return hourlyFirstRate + (hours - 1) * hourlyAdditionalRate;
}

bool ParkingSystem::predictAvailabilityForHour(int hour,
                                               double &availablePercent,
                                               int &sampleDays) const
{
    availablePercent = 0.0;
    sampleDays = 0;
    if (hour < 0 || hour > 23)
        return false;

    bool sampled[30] = {};
    int occupied[30] = {};
    std::tm today = {};
    std::time_t now = std::time(nullptr);
    std::tm *localNow = std::localtime(&now);
    if (localNow == nullptr)
        return false;
    today = *localNow;

    for (HistoryNode *record = historyHead; record != nullptr; record = record->next)
    {
        std::tm entryDate = {};
        std::tm exitDate = {};
        std::tm *entryLocal = std::localtime(&record->entryTime);
        if (entryLocal == nullptr)
            continue;
        entryDate = *entryLocal;
        std::tm *exitLocal = std::localtime(&record->exitTime);
        if (exitLocal == nullptr)
            continue;
        exitDate = *exitLocal;

        for (int day = 0; day < 30; ++day)
        {
            std::tm target = today;
            target.tm_mday -= day;
            target.tm_hour = hour;
            target.tm_min = 0;
            target.tm_sec = 0;
            target.tm_isdst = -1;
            const std::time_t targetTime = std::mktime(&target);

            std::tm date = target;
            if (entryDate.tm_year == date.tm_year && entryDate.tm_yday == date.tm_yday)
                sampled[day] = true;
            if (exitDate.tm_year == date.tm_year && exitDate.tm_yday == date.tm_yday)
                sampled[day] = true;
            if (record->entryTime <= targetTime && targetTime < record->exitTime)
            {
                sampled[day] = true;
                ++occupied[day];
            }
        }
    }

    double occupancyTotal = 0.0;
    for (int day = 0; day < 30; ++day)
    {
        if (!sampled[day])
            continue;
        occupancyTotal += occupied[day] > slotCount ? slotCount : occupied[day];
        ++sampleDays;
    }
    if (sampleDays == 0)
        return false;

    const double averageOccupancy = occupancyTotal / sampleDays;
    availablePercent = 100.0 * (slotCount - averageOccupancy) / slotCount;
    return true;
}

bool ParkingSystem::exitVehicle(const std::string &registration)
{
    std::string normalized = toUpper(registration);
    ParkedNode *node = searchVehicleHashed(normalized);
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
        std::string status = slotData[i].occupied ? "Occupied" : "Available";
        std::cout << "Slot " << std::setw(2) << slotData[i].slotNumber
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
    parkedHead = mergeSortBy(parkedHead, 0);
}

void ParkingSystem::sortParkedVehiclesByParkingTime()
{
    parkedHead = mergeSortBy(parkedHead, 1);
}

void ParkingSystem::sortParkedVehiclesBySlot()
{
    parkedHead = mergeSortBy(parkedHead, 2);
}

ParkedNode *ParkingSystem::mergeSortBy(ParkedNode *head, int sortMode)
{
    if (head == nullptr || head->next == nullptr)
        return head;

    ParkedNode *slow = head;
    ParkedNode *fast = head->next;
    while (fast != nullptr && fast->next != nullptr)
    {
        slow = slow->next;
        fast = fast->next->next;
    }

    ParkedNode *right = slow->next;
    slow->next = nullptr;
    ParkedNode *leftSorted = mergeSortBy(head, sortMode);
    ParkedNode *rightSorted = mergeSortBy(right, sortMode);
    return mergeSorted(leftSorted, rightSorted, sortMode);
}

ParkedNode *ParkingSystem::mergeSorted(ParkedNode *left,
                                       ParkedNode *right,
                                       int sortMode)
{
    ParkedNode sentinel;
    ParkedNode *tail = &sentinel;
    sentinel.next = nullptr;
    while (left != nullptr && right != nullptr)
    {
        bool takeLeft = false;
        if (sortMode == 0)
            takeLeft = left->vehicle.registration <= right->vehicle.registration;
        else if (sortMode == 1)
            takeLeft = left->vehicle.entryTime <= right->vehicle.entryTime;
        else
            takeLeft = left->vehicle.slotNumber <= right->vehicle.slotNumber;

        ParkedNode *selected = takeLeft ? left : right;
        if (takeLeft)
            left = left->next;
        else
            right = right->next;
        tail->next = selected;
        tail = selected;
    }
    tail->next = left != nullptr ? left : right;
    return sentinel.next;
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
        if (!slotData[i].occupied)
            ++count;
    return count;
}

int ParkingSystem::capacity() const
{
    return slotCount;
}

bool ParkingSystem::setCapacity(int newCapacity)
{
    if (newCapacity < 1 || newCapacity > MAX_SLOTS || newCapacity < parkedCount())
        return false;

    for (ParkedNode *node = parkedHead; node != nullptr; node = node->next)
        if (node->vehicle.slotNumber > newCapacity)
            return false;

    for (int i = 0; i < MAX_SLOTS; ++i)
    {
        slotData[i].slotNumber = i + 1;
        slotData[i].occupied = false;
    }

    slotCount = newCapacity;
    for (ParkedNode *node = parkedHead; node != nullptr; node = node->next)
        occupySlot(node->vehicle.slotNumber);
    processWaitingQueue();
    return true;
}

bool ParkingSystem::setFeeRates(long long firstHour, long long additionalHour)
{
    if (firstHour < 0 || additionalHour < 0)
        return false;
    hourlyFirstRate = firstHour;
    hourlyAdditionalRate = additionalHour;
    return true;
}

long long ParkingSystem::firstHourRate() const
{
    return hourlyFirstRate;
}

long long ParkingSystem::additionalHourRate() const
{
    return hourlyAdditionalRate;
}

bool ParkingSystem::restoreParkedVehicle(const std::string &registration,
                                         const std::string &ownerName,
                                         const std::string &vehicleType,
                                         int slotNumber,
                                         std::time_t entryTime)
{
    if (registration.empty() || ownerName.empty() || vehicleType.empty() ||
        slotNumber < 1 || slotNumber > slotCount ||
        isDuplicateRegistration(registration) || slotData[slotNumber - 1].occupied)
        return false;

    ParkedNode *node = new (std::nothrow) ParkedNode;
    if (node == nullptr)
        return false;
    node->vehicle.registration = toUpper(registration);
    node->vehicle.ownerName = trim(ownerName);
    node->vehicle.vehicleType = trim(vehicleType);
    node->vehicle.slotNumber = slotNumber;
    node->vehicle.entryTime = entryTime;
    if (!registrationIndex.insert(node->vehicle.registration, node))
    {
        delete node;
        return false;
    }
    node->next = parkedHead;
    parkedHead = node;
    occupySlot(slotNumber);
    return true;
}

bool ParkingSystem::restoreWaitingVehicle(const std::string &registration,
                                          const std::string &ownerName,
                                          const std::string &vehicleType)
{
    if (registration.empty() || ownerName.empty() || vehicleType.empty() ||
        isDuplicateRegistration(registration))
        return false;
    int before = waitingCount();
    addWaitingVehicle(toUpper(registration), trim(ownerName), trim(vehicleType));
    return waitingCount() == before + 1;
}

bool ParkingSystem::restoreHistoryRecord(const std::string &registration,
                                         const std::string &ownerName,
                                         const std::string &vehicleType,
                                         int slotNumber,
                                         std::time_t entryTime,
                                         std::time_t exitTime,
                                         long long fee)
{
    HistoryNode *node = new (std::nothrow) HistoryNode;
    if (node == nullptr)
        return false;
    node->registration = toUpper(registration);
    node->ownerName = ownerName;
    node->vehicleType = vehicleType;
    node->slotNumber = slotNumber;
    node->entryTime = entryTime;
    node->exitTime = exitTime;
    node->fee = fee;
    node->next = historyHead;
    historyHead = node;
    return true;
}

void ParkingSystem::clear()
{
    while (parkedHead != nullptr)
    {
        ParkedNode *oldNode = parkedHead;
        parkedHead = parkedHead->next;
        delete oldNode;
    }
    while (waitingHead != nullptr)
    {
        WaitingNode *oldNode = waitingHead;
        waitingHead = waitingHead->next;
        delete oldNode;
    }
    while (historyHead != nullptr)
    {
        HistoryNode *oldNode = historyHead;
        historyHead = historyHead->next;
        delete oldNode;
    }
    waitingTail = nullptr;
    registrationIndex.clear();
    for (int i = 0; i < slotCount; ++i)
        slotData[i].occupied = false;
}

ParkedNode *ParkingSystem::parkedVehicles() const
{
    return parkedHead;
}

WaitingNode *ParkingSystem::waitingVehicles() const
{
    return waitingHead;
}

HistoryNode *ParkingSystem::historyRecords() const
{
    return historyHead;
}

const ParkingSlot *ParkingSystem::parkingSlots() const
{
    return slotData;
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
