#include "Database/ParkingDatabase.h"
#include "ParkingSystem.h"

#include <QCoreApplication>
#include <QTemporaryDir>

#include <cstdio>
#include <iostream>

namespace
{
    int failures = 0;

    void check(bool condition, const char *description)
    {
        std::cout << (condition ? "[PASS] " : "[FAIL] ") << description << "\n";
        if (!condition)
            ++failures;
    }
}

int main(int argc, char *argv[])
{
    QCoreApplication application(argc, argv);
    QTemporaryDir temporaryDirectory;
    check(temporaryDirectory.isValid(), "Temporary database directory is available");
    if (!temporaryDirectory.isValid())
        return 1;

    const QString databasePath = temporaryDirectory.filePath(QStringLiteral("parking.sqlite"));
    ParkingDatabase database;
    QString error;
    check(database.open(databasePath, &error), "SQLite connection opens");
    if (!error.isEmpty())
        std::cerr << error.toStdString() << "\n";
    check(database.initializeSchema(&error), "Database schema initializes");

    ParkingSystem original(2);
    original.setFeeRates(75, 25);
    check(original.parkVehicle("DB-101", "Amira", "Car"), "Active vehicle parks");
    check(original.parkVehicle("DB-102", "Noah", "Motorcycle"), "Second vehicle parks");
    check(!original.parkVehicle("DB-103", "Mina", "Car"), "Overflow vehicle enters queue");
    check(original.exitVehicle("DB-101"), "Vehicle exit creates a history item");
    check(database.saveSnapshot(original, &error), "Snapshot saves transactionally to SQLite");
    if (!error.isEmpty())
        std::cerr << error.toStdString() << "\n";

    ParkingSystem restored(10);
    check(database.loadInto(restored, &error), "Restart loads database into DSA structures");
    if (!error.isEmpty())
        std::cerr << error.toStdString() << "\n";
    check(restored.parkedCount() == 2, "Two currently parked vehicles restored");
    check(restored.waitingCount() == 0, "Waiting queue restored in FCFS state");
    check(restored.historyCount() == 1, "Exited vehicle history restored");
    check(restored.searchVehicleHashed("db-103") != nullptr,
          "Hash lookup rebuilt after database restore");
    check(restored.firstHourRate() == 75 && restored.additionalHourRate() == 25,
          "Configured billing rates restored");

    return failures == 0 ? 0 : 1;
}
