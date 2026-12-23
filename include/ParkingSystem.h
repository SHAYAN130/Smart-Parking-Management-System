#ifndef PARKING_SYSTEM_H
#define PARKING_SYSTEM_H

#include <string>
#include <ctime>
#include "DSA/RegistrationHashTable.h"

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
    explicit ParkingSystem(int slotCount = 10);
    ~ParkingSystem();

    bool parkVehicle(const std::string &registration,
                     const std::string &ownerName,
                     const std::string &vehicleType);
    bool updateVehicle(const std::string &registration,
                       const std::string &ownerName,
                       const std::string &vehicleType);
    bool exitVehicle(const std::string &registration);
    ParkedNode *searchVehicle(const std::string &registration) const;
    ParkedNode *searchVehicleHashed(const std::string &registration) const;
    void displayParkedVehicles() const;
    void displaySlots() const;
    void displayWaitingQueue() const;
    void displayHistory() const;
    void sortParkedVehiclesByRegistration();
    void sortParkedVehiclesByParkingTime();
    void sortParkedVehiclesBySlot();
    void displayStatistics() const;
    bool isDuplicateRegistration(const std::string &registration) const;
    bool restoreParkedVehicle(const std::string &registration,
                              const std::string &ownerName,
                              const std::string &vehicleType,
                              int slotNumber,
                              std::time_t entryTime);
    bool restoreWaitingVehicle(const std::string &registration,
                               const std::string &ownerName,
                               const std::string &vehicleType);
    bool restoreHistoryRecord(const std::string &registration,
                              const std::string &ownerName,
                              const std::string &vehicleType,
                              int slotNumber,
                              std::time_t entryTime,
                              std::time_t exitTime,
                              long long fee);
    void clear();
    bool setCapacity(int newCapacity);
    bool setFeeRates(long long firstHour, long long additionalHour);
    long long firstHourRate() const;
    long long additionalHourRate() const;

    int parkedCount() const;
    int waitingCount() const;
    int historyCount() const;
    int availableSlotCount() const;
    int capacity() const;
    ParkedNode *parkedVehicles() const;
    WaitingNode *waitingVehicles() const;
    HistoryNode *historyRecords() const;
    const ParkingSlot *parkingSlots() const;
    long long calculateFee(std::time_t entryTime, std::time_t exitTime) const;
    bool predictAvailabilityForHour(int hour,
                                    double &availablePercent,
                                    int &sampleDays) const;

private:
    static const int MAX_SLOTS = 20;
    ParkingSlot slotData[MAX_SLOTS];
    int slotCount;
    ParkedNode *parkedHead;
    WaitingNode *waitingHead;
    WaitingNode *waitingTail;
    HistoryNode *historyHead;
    RegistrationHashTable registrationIndex;
    long long hourlyFirstRate;
    long long hourlyAdditionalRate;

    int findAvailableSlot() const;
    void freeSlot(int slotNumber);
    void occupySlot(int slotNumber);
    void addWaitingVehicle(const std::string &registration,
                           const std::string &ownerName,
                           const std::string &vehicleType);
    void processWaitingQueue();
    void removeParkedNode(ParkedNode *node);
    static ParkedNode *mergeSortBy(ParkedNode *head, int sortMode);
    static ParkedNode *mergeSorted(ParkedNode *left, ParkedNode *right, int sortMode);
    static std::string trim(const std::string &text);
    static std::string toUpper(const std::string &text);
    static std::string formatTime(std::time_t value);
};

#endif
