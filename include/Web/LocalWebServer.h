#ifndef LOCAL_WEB_SERVER_H
#define LOCAL_WEB_SERVER_H

#include <QByteArray>
#include <QHash>
#include <QObject>
#include <QTcpServer>

class ParkingDatabase;
class ParkingSystem;
class QTcpSocket;

class LocalWebServer
{
public:
    LocalWebServer(ParkingSystem &parking, ParkingDatabase &database);
    ~LocalWebServer();

    LocalWebServer(const LocalWebServer &) = delete;
    LocalWebServer &operator=(const LocalWebServer &) = delete;

    bool start(quint16 port, QString *errorMessage = nullptr);
    quint16 port() const;

private:
    ParkingSystem &parking;
    ParkingDatabase &database;
    QTcpServer server;
    QHash<QTcpSocket *, QByteArray> requestBuffers;

    void acceptConnections();
    void readRequest(QTcpSocket *socket);
    void processRequest(QTcpSocket *socket, const QByteArray &request);
    void sendJson(QTcpSocket *socket, int statusCode, const QByteArray &body);
    void sendText(QTcpSocket *socket, int statusCode, const QByteArray &body,
                  const QByteArray &contentType);
    QByteArray stateJson() const;
    bool saveSnapshot(QString *errorMessage);
};

#endif
