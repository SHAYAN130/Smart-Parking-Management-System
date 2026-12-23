#include "Database/ParkingDatabase.h"

#include "DSA/ParkingGraph.h"
#include "ParkingSystem.h"

#include <QDir>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace
{
    const char *CONNECTION_NAME = "smart-parking-sqlite";
}

ParkingDatabase::ParkingDatabase()
{
}

ParkingDatabase::~ParkingDatabase()
{
    if (database.isValid())
    {
        const QString connection = database.connectionName();
        database.close();
        database = QSqlDatabase();
        QSqlDatabase::removeDatabase(connection);
    }
}

QString ParkingDatabase::toSqlError(const QString &context, const QString &detail)
{
    return context + QStringLiteral(": ") + detail;
}

bool ParkingDatabase::open(const QString &filePath, QString *errorMessage)
{
    databasePath = QFileInfo(filePath).absoluteFilePath();
    if (!QDir().mkpath(QFileInfo(databasePath).absolutePath()))
    {
        if (errorMessage)
            *errorMessage = QStringLiteral("Could not create the application data directory.");
        return false;
    }

    if (QSqlDatabase::contains(CONNECTION_NAME))
    {
        QSqlDatabase existing = QSqlDatabase::database(CONNECTION_NAME);
        existing.close();
        existing = QSqlDatabase();
        QSqlDatabase::removeDatabase(CONNECTION_NAME);
    }

    database = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), CONNECTION_NAME);
    database.setDatabaseName(databasePath);
    if (!database.open())
    {
        if (errorMessage)
            *errorMessage = toSqlError(QStringLiteral("Opening SQLite database"),
                                       database.lastError().text());
        return false;
    }
    return execute(QStringLiteral("PRAGMA foreign_keys = ON"), errorMessage);
}

bool ParkingDatabase::execute(const QString &sql, QString *errorMessage)
{
    QSqlQuery query(database);
    if (query.exec(sql))
        return true;
    if (errorMessage)
        *errorMessage = toSqlError(QStringLiteral("SQLite operation failed"),
                                   query.lastError().text());
    return false;
}

bool ParkingDatabase::initializeSchema(QString *errorMessage)
{
    const char *statements[] = {
        "CREATE TABLE IF NOT EXISTS vehicles ("
        "registration TEXT PRIMARY KEY COLLATE NOCASE,"
        "owner_name TEXT NOT NULL,"
        "vehicle_type TEXT NOT NULL)",
        "CREATE TABLE IF NOT EXISTS parking_slots ("
        "slot_number INTEGER PRIMARY KEY,"
        "zone TEXT NOT NULL,"
        "occupied INTEGER NOT NULL CHECK(occupied IN (0, 1)))",
        "CREATE TABLE IF NOT EXISTS parking_records ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "registration TEXT NOT NULL REFERENCES vehicles(registration),"
        "slot_number INTEGER NOT NULL REFERENCES parking_slots(slot_number),"
        "entry_time INTEGER NOT NULL,"
        "exit_time INTEGER,"
        "fee INTEGER NOT NULL DEFAULT 0)",
        "CREATE UNIQUE INDEX IF NOT EXISTS ux_active_vehicle "
        "ON parking_records(registration) WHERE exit_time IS NULL",
        "CREATE TABLE IF NOT EXISTS waiting_queue ("
        "position INTEGER PRIMARY KEY,"
        "registration TEXT NOT NULL UNIQUE REFERENCES vehicles(registration))",
        "CREATE TABLE IF NOT EXISTS parking_history ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "registration TEXT NOT NULL REFERENCES vehicles(registration),"
        "owner_name TEXT NOT NULL,"
        "vehicle_type TEXT NOT NULL,"
        "slot_number INTEGER NOT NULL,"
        "entry_time INTEGER NOT NULL,"
        "exit_time INTEGER NOT NULL,"
        "fee INTEGER NOT NULL)",
        "CREATE TABLE IF NOT EXISTS settings ("
        "setting_key TEXT PRIMARY KEY,"
        "setting_value TEXT NOT NULL)",
        "INSERT OR IGNORE INTO settings(setting_key, setting_value) VALUES"
        "('capacity', '10'), ('first_hour_rate', '50'), ('additional_hour_rate', '30')"};

    for (std::size_t i = 0; i < sizeof(statements) / sizeof(statements[0]); ++i)
        if (!execute(QString::fromUtf8(statements[i]), errorMessage))
            return false;
    return true;
}

bool ParkingDatabase::ensureVehicle(const QString &registration,
                                    const QString &owner,
                                    const QString &type,
                                    bool updateExisting,
                                    QString *errorMessage)
{
    QSqlQuery query(database);
    query.prepare(updateExisting
                      ? QStringLiteral(
                            "INSERT INTO vehicles(registration, owner_name, vehicle_type) VALUES(?, ?, ?) "
                            "ON CONFLICT(registration) DO UPDATE SET "
                            "owner_name = excluded.owner_name, vehicle_type = excluded.vehicle_type")
                      : QStringLiteral(
                            "INSERT OR IGNORE INTO vehicles(registration, owner_name, vehicle_type) "
                            "VALUES(?, ?, ?)"));
    query.addBindValue(registration);
    query.addBindValue(owner);
    query.addBindValue(type);
    if (query.exec())
        return true;
    if (errorMessage)
        *errorMessage = toSqlError(QStringLiteral("Saving vehicle"),
                                   query.lastError().text());
    return false;
}

bool ParkingDatabase::saveSnapshot(const ParkingSystem &parking, QString *errorMessage)
{
    if (!database.isOpen())
    {
        if (errorMessage)
            *errorMessage = QStringLiteral("The SQLite database is not open.");
        return false;
    }
    if (!database.transaction())
    {
        if (errorMessage)
            *errorMessage = toSqlError(QStringLiteral("Starting database transaction"),
                                       database.lastError().text());
        return false;
    }

    const char *clearStatements[] = {
        "DELETE FROM parking_history",
        "DELETE FROM parking_records",
        "DELETE FROM waiting_queue",
        "DELETE FROM parking_slots",
        "DELETE FROM vehicles"};
    for (std::size_t i = 0; i < sizeof(clearStatements) / sizeof(clearStatements[0]); ++i)
    {
        if (!execute(QString::fromUtf8(clearStatements[i]), errorMessage))
        {
            database.rollback();
            return false;
        }
    }

    QSqlQuery slotQuery(database);
    slotQuery.prepare(QStringLiteral(
        "INSERT INTO parking_slots(slot_number, zone, occupied) VALUES(?, ?, ?)"));
    const ParkingSlot *slotData = parking.parkingSlots();
    ParkingGraph zones;
    for (int i = 0; i < parking.capacity(); ++i)
    {
        slotQuery.bindValue(0, slotData[i].slotNumber);
        slotQuery.bindValue(
            1, QString::fromStdString(zones.zoneName(i % zones.zoneCount())));
        slotQuery.bindValue(2, slotData[i].occupied ? 1 : 0);
        if (!slotQuery.exec())
        {
            if (errorMessage)
                *errorMessage = toSqlError(QStringLiteral("Saving parking slots"),
                                           slotQuery.lastError().text());
            database.rollback();
            return false;
        }
    }

    QSqlQuery activeQuery(database);
    activeQuery.prepare(QStringLiteral(
        "INSERT INTO parking_records(registration, slot_number, entry_time, exit_time, fee) "
        "VALUES(?, ?, ?, NULL, 0)"));
    for (ParkedNode *node = parking.parkedVehicles(); node != nullptr; node = node->next)
    {
        const QString registration = QString::fromStdString(node->vehicle.registration);
        if (!ensureVehicle(registration,
                           QString::fromStdString(node->vehicle.ownerName),
                           QString::fromStdString(node->vehicle.vehicleType),
                           true,
                           errorMessage))
        {
            database.rollback();
            return false;
        }
        activeQuery.bindValue(0, registration);
        activeQuery.bindValue(1, node->vehicle.slotNumber);
        activeQuery.bindValue(2, static_cast<qlonglong>(node->vehicle.entryTime));
        if (!activeQuery.exec())
        {
            if (errorMessage)
                *errorMessage = toSqlError(QStringLiteral("Saving active parking record"),
                                           activeQuery.lastError().text());
            database.rollback();
            return false;
        }
    }

    QSqlQuery queueQuery(database);
    queueQuery.prepare(QStringLiteral(
        "INSERT INTO waiting_queue(position, registration) VALUES(?, ?)"));
    int position = 1;
    for (WaitingNode *node = parking.waitingVehicles(); node != nullptr; node = node->next)
    {
        const QString registration = QString::fromStdString(node->registration);
        if (!ensureVehicle(registration,
                           QString::fromStdString(node->ownerName),
                           QString::fromStdString(node->vehicleType),
                           true,
                           errorMessage))
        {
            database.rollback();
            return false;
        }
        queueQuery.bindValue(0, position++);
        queueQuery.bindValue(1, registration);
        if (!queueQuery.exec())
        {
            if (errorMessage)
                *errorMessage = toSqlError(QStringLiteral("Saving waiting queue"),
                                           queueQuery.lastError().text());
            database.rollback();
            return false;
        }
    }

    QSqlQuery historyQuery(database);
    historyQuery.prepare(QStringLiteral(
        "INSERT INTO parking_history(registration, owner_name, vehicle_type, slot_number, "
        "entry_time, exit_time, fee) VALUES(?, ?, ?, ?, ?, ?, ?)"));
    for (HistoryNode *node = parking.historyRecords(); node != nullptr; node = node->next)
    {
        const QString registration = QString::fromStdString(node->registration);
        if (!ensureVehicle(registration,
                           QString::fromStdString(node->ownerName),
                           QString::fromStdString(node->vehicleType),
                           false,
                           errorMessage))
        {
            database.rollback();
            return false;
        }
        historyQuery.bindValue(0, registration);
        historyQuery.bindValue(1, QString::fromStdString(node->ownerName));
        historyQuery.bindValue(2, QString::fromStdString(node->vehicleType));
        historyQuery.bindValue(3, node->slotNumber);
        historyQuery.bindValue(4, static_cast<qlonglong>(node->entryTime));
        historyQuery.bindValue(5, static_cast<qlonglong>(node->exitTime));
        historyQuery.bindValue(6, node->fee);
        if (!historyQuery.exec())
        {
            if (errorMessage)
                *errorMessage = toSqlError(QStringLiteral("Saving parking history"),
                                           historyQuery.lastError().text());
            database.rollback();
            return false;
        }
    }

    QSqlQuery settingQuery(database);
    settingQuery.prepare(QStringLiteral(
        "INSERT INTO settings(setting_key, setting_value) VALUES(?, ?) "
        "ON CONFLICT(setting_key) DO UPDATE SET setting_value = excluded.setting_value"));
    const QString keys[] = {
        QStringLiteral("capacity"),
        QStringLiteral("first_hour_rate"),
        QStringLiteral("additional_hour_rate")};
    const qlonglong values[] = {
        parking.capacity(), parking.firstHourRate(), parking.additionalHourRate()};
    for (int i = 0; i < 3; ++i)
    {
        settingQuery.bindValue(0, keys[i]);
        settingQuery.bindValue(1, QString::number(values[i]));
        if (!settingQuery.exec())
        {
            if (errorMessage)
                *errorMessage = toSqlError(QStringLiteral("Saving settings"),
                                           settingQuery.lastError().text());
            database.rollback();
            return false;
        }
    }

    if (!database.commit())
    {
        if (errorMessage)
            *errorMessage = toSqlError(QStringLiteral("Committing database transaction"),
                                       database.lastError().text());
        database.rollback();
        return false;
    }
    return true;
}

bool ParkingDatabase::loadInto(ParkingSystem &parking, QString *errorMessage)
{
    if (!database.isOpen())
    {
        if (errorMessage)
            *errorMessage = QStringLiteral("The SQLite database is not open.");
        return false;
    }

    int capacity = 10;
    long long firstRate = 50;
    long long extraRate = 30;
    QSqlQuery settings(database);
    if (!settings.exec(QStringLiteral("SELECT setting_key, setting_value FROM settings")))
    {
        if (errorMessage)
            *errorMessage = toSqlError(QStringLiteral("Loading settings"),
                                       settings.lastError().text());
        return false;
    }
    while (settings.next())
    {
        const QString key = settings.value(0).toString();
        bool ok = false;
        const qlonglong value = settings.value(1).toLongLong(&ok);
        if (!ok)
            continue;
        if (key == QStringLiteral("capacity"))
            capacity = static_cast<int>(value);
        else if (key == QStringLiteral("first_hour_rate"))
            firstRate = value;
        else if (key == QStringLiteral("additional_hour_rate"))
            extraRate = value;
    }

    parking.clear();
    if (!parking.setCapacity(capacity) || !parking.setFeeRates(firstRate, extraRate))
    {
        if (errorMessage)
            *errorMessage = QStringLiteral("Stored settings are outside supported limits.");
        return false;
    }

    QSqlQuery active(database);
    if (!active.exec(QStringLiteral(
            "SELECT r.registration, v.owner_name, v.vehicle_type, r.slot_number, r.entry_time "
            "FROM parking_records r JOIN vehicles v ON v.registration = r.registration "
            "WHERE r.exit_time IS NULL ORDER BY r.slot_number")))
    {
        if (errorMessage)
            *errorMessage = toSqlError(QStringLiteral("Loading parked vehicles"),
                                       active.lastError().text());
        return false;
    }
    while (active.next())
    {
        if (!parking.restoreParkedVehicle(
                active.value(0).toString().toStdString(),
                active.value(1).toString().toStdString(),
                active.value(2).toString().toStdString(),
                active.value(3).toInt(),
                static_cast<std::time_t>(active.value(4).toLongLong())))
        {
            if (errorMessage)
                *errorMessage = QStringLiteral("A stored parked record could not be restored.");
            return false;
        }
    }

    QSqlQuery waiting(database);
    if (!waiting.exec(QStringLiteral(
            "SELECT v.registration, v.owner_name, v.vehicle_type "
            "FROM waiting_queue q JOIN vehicles v ON v.registration = q.registration "
            "ORDER BY q.position")))
    {
        if (errorMessage)
            *errorMessage = toSqlError(QStringLiteral("Loading waiting queue"),
                                       waiting.lastError().text());
        return false;
    }
    while (waiting.next())
    {
        if (!parking.restoreWaitingVehicle(waiting.value(0).toString().toStdString(),
                                           waiting.value(1).toString().toStdString(),
                                           waiting.value(2).toString().toStdString()))
        {
            if (errorMessage)
                *errorMessage = QStringLiteral("A stored waiting vehicle could not be restored.");
            return false;
        }
    }

    QSqlQuery history(database);
    if (!history.exec(QStringLiteral(
            "SELECT h.registration, h.owner_name, h.vehicle_type, h.slot_number, "
            "h.entry_time, h.exit_time, h.fee "
            "FROM parking_history h "
            "ORDER BY h.exit_time ASC, h.id ASC")))
    {
        if (errorMessage)
            *errorMessage = toSqlError(QStringLiteral("Loading parking history"),
                                       history.lastError().text());
        return false;
    }
    while (history.next())
    {
        if (!parking.restoreHistoryRecord(
            history.value(0).toString().toStdString(),
            history.value(1).toString().toStdString(),
            history.value(2).toString().toStdString(),
            history.value(3).toInt(),
            static_cast<std::time_t>(history.value(4).toLongLong()),
            static_cast<std::time_t>(history.value(5).toLongLong()),
            history.value(6).toLongLong()))
        {
            if (errorMessage)
                *errorMessage = QStringLiteral("A history record could not be restored.");
            return false;
        }
    }
    return true;
}

QString ParkingDatabase::filePath() const
{
    return databasePath;
}
