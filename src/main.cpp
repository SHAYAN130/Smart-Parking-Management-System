#include "Database/ParkingDatabase.h"
#include "GUI/MainWindow.h"
#include "ParkingSystem.h"

#include <QApplication>
#include <QMessageBox>
#include <QStandardPaths>
#include <QDir>

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("University DSA Project"));
    QCoreApplication::setApplicationName(QStringLiteral("Smart Parking"));

    const QString appDataDirectory =
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (!QDir().mkpath(appDataDirectory))
    {
        QMessageBox::critical(nullptr, QStringLiteral("Startup error"),
                              QStringLiteral("Could not create the application data directory."));
        return 1;
    }

    ParkingDatabase database;
    QString error;
    const QString databasePath = appDataDirectory + QStringLiteral("/smart_parking.sqlite");
    if (!database.open(databasePath, &error) ||
        !database.initializeSchema(&error))
    {
        QMessageBox::critical(nullptr, QStringLiteral("Database error"), error);
        return 1;
    }

    ParkingSystem parking(10);
    if (!database.loadInto(parking, &error))
    {
        QMessageBox::critical(nullptr, QStringLiteral("Database error"),
                              QStringLiteral("Could not restore saved parking data:\n%1").arg(error));
        return 1;
    }

    MainWindow window(parking, database);
    window.show();
    return application.exec();
}
