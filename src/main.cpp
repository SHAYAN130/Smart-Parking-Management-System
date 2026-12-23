#include "Database/ParkingDatabase.h"
#include "GUI/MainWindow.h"
#include "ParkingSystem.h"
#include "Web/LocalWebServer.h"

#include <QApplication>
#include <QDesktopServices>
#include <QMessageBox>
#include <QStandardPaths>
#include <QDir>
#include <QUrl>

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

    if (application.arguments().contains(QStringLiteral("--desktop")))
    {
        MainWindow window(parking, database);
        window.show();
        return application.exec();
    }

    LocalWebServer webServer(parking, database);
    QString serverError;
    if (!webServer.start(8080, &serverError))
    {
        QMessageBox::critical(nullptr, QStringLiteral("Web server error"),
                              QStringLiteral("Could not start the localhost server: %1")
                                  .arg(serverError));
        return 1;
    }

    const QUrl address(QStringLiteral("http://127.0.0.1:%1").arg(webServer.port()));
    if (!QDesktopServices::openUrl(address))
        QMessageBox::information(nullptr, QStringLiteral("Smart Parking"),
                                 QStringLiteral("Open this address in your browser: %1")
                                     .arg(address.toString()));
    return application.exec();
}
