#ifndef PARKING_DATABASE_H
#define PARKING_DATABASE_H

#include <QSqlDatabase>
#include <QString>

class ParkingSystem;

class ParkingDatabase
{
public:
    ParkingDatabase();
    ~ParkingDatabase();

    ParkingDatabase(const ParkingDatabase &) = delete;
    ParkingDatabase &operator=(const ParkingDatabase &) = delete;

    bool open(const QString &filePath, QString *errorMessage = nullptr);
    bool initializeSchema(QString *errorMessage = nullptr);
    bool loadInto(ParkingSystem &parking, QString *errorMessage = nullptr);
    bool saveSnapshot(const ParkingSystem &parking, QString *errorMessage = nullptr);
    QString filePath() const;

private:
    QSqlDatabase database;
    QString databasePath;

    bool execute(const QString &sql, QString *errorMessage = nullptr);
    bool ensureVehicle(const QString &registration,
                       const QString &owner,
                       const QString &type,
                       bool updateExisting,
                       QString *errorMessage);
    static QString toSqlError(const QString &context, const QString &detail);
};

#endif
