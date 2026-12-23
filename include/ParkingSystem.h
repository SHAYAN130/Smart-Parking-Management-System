#ifndef PARKING_SYSTEM_H
#define PARKING_SYSTEM_H

#include <string>
#include <ctime>

struct ParkingSlot
{
    int slotNumber;
    bool occupied;
};

struct VehicleRecord
{
    std::string registration;
    std::string ownerName;
    std::string vehicleType;
    int slotNumber;
    std::time_t entryTime;
};

struct ParkedNode
{
    VehicleRecord vehicle;
    ParkedNode *next;
};

struct WaitingNode
{
    std::string registration;
    std::string ownerName;
    std::string vehicleType;
    WaitingNode *next;
};

struct HistoryNode
{
    std::string registration;
    std::string ownerName;
    std::string vehicleType;
    int slotNumber;
    std::time_t entryTime;
    std::time_t exitTime;
    long long fee;
    HistoryNode *next;
};

class ParkingSystem
{
public:
    ParkingSystem(int slotCount = 10, const std::string &dataFile = "data/parking_records.txt");
    ~ParkingSystem();

    bool parkVehicle(const std::string &registration,
                     const std::string &ownerName,
                     const std::string &vehicleType);
    bool exitVehicle(const std::string &registration);
    ParkedNode *searchVehicle(const std::string &registration) const;
    void displayParkedVehicles() const;
    void displaySlots() const;
    void displayWaitingQueue() const;
    void displayHistory() const;
    void sortParkedVehiclesByRegistration();
    void sortParkedVehiclesByParkingTime();
    void displayStatistics() const;
    void saveToFile() const;
    bool loadFromFile();
    bool isDuplicateRegistration(const std::string &registration) const;

    int parkedCount() const;
    int waitingCount() const;
    int historyCount() const;
    int availableSlotCount() const;
    long long calculateFee(std::time_t entryTime, std::time_t exitTime) const;

private:
    static const int MAX_SLOTS = 20;
    ParkingSlot slots[MAX_SLOTS];
    int slotCount;
    ParkedNode *parkedHead;
    WaitingNode *waitingHead;
    WaitingNode *waitingTail;
    HistoryNode *historyHead;
    std::string dataFile;

    int findAvailableSlot() const;
    void freeSlot(int slotNumber);
    void occupySlot(int slotNumber);
    void addWaitingVehicle(const std::string &registration,
                           const std::string &ownerName,
                           const std::string &vehicleType);
    void processWaitingQueue();
    void removeParkedNode(ParkedNode *node);
    static std::string trim(const std::string &text);
    static std::string toUpper(const std::string &text);
    static std::string formatTime(std::time_t value);
    static std::string escapeField(const std::string &text);
    static std::string unescapeField(const std::string &text);
};

#endif
