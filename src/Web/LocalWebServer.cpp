#include "Web/LocalWebServer.h"

#include "Database/ParkingDatabase.h"
#include "ParkingSystem.h"

#include <QDateTime>
#include <QFile>
#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTcpSocket>
#include <QUrl>
#include <QUrlQuery>

#include <ctime>

namespace
{
constexpr qsizetype MAX_REQUEST_BYTES = 1024 * 1024;
constexpr int MAX_PARKING_CAPACITY = 20;

QString timestamp(std::time_t value)
{
    return QDateTime::fromSecsSinceEpoch(static_cast<qint64>(value))
        .toString(Qt::ISODate);
}

QJsonObject vehicleJson(const VehicleRecord &vehicle)
{
    QJsonObject result;
    result.insert(QStringLiteral("registration"),
                  QString::fromStdString(vehicle.registration));
    result.insert(QStringLiteral("owner"),
                  QString::fromStdString(vehicle.ownerName));
    result.insert(QStringLiteral("type"),
                  QString::fromStdString(vehicle.vehicleType));
    result.insert(QStringLiteral("slot"), vehicle.slotNumber);
    result.insert(QStringLiteral("entryTime"), timestamp(vehicle.entryTime));
    return result;
}

QJsonObject errorJson(const QString &message)
{
    QJsonObject result;
    result.insert(QStringLiteral("error"), message);
    return result;
}

QByteArray statusText(int statusCode)
{
    switch (statusCode)
    {
    case 200:
        return "OK";
    case 202:
        return "Accepted";
    case 400:
        return "Bad Request";
    case 403:
        return "Forbidden";
    case 404:
        return "Not Found";
    case 405:
        return "Method Not Allowed";
    case 409:
        return "Conflict";
    case 413:
        return "Payload Too Large";
    case 500:
        return "Internal Server Error";
    default:
        return "Service Unavailable";
    }
}
}

LocalWebServer::LocalWebServer(ParkingSystem &parkingSystem,
                               ParkingDatabase &parkingDatabase)
    : parking(parkingSystem), database(parkingDatabase)
{
    QObject::connect(&server, &QTcpServer::newConnection,
                     [this]() { acceptConnections(); });
}

LocalWebServer::~LocalWebServer()
{
    for (QTcpSocket *socket : requestBuffers.keys())
        socket->disconnectFromHost();
}

bool LocalWebServer::start(quint16 requestedPort, QString *errorMessage)
{
    if (!server.listen(QHostAddress::LocalHost, requestedPort))
    {
        if (errorMessage != nullptr)
            *errorMessage = server.errorString();
        return false;
    }
    return true;
}

quint16 LocalWebServer::port() const
{
    return server.serverPort();
}

void LocalWebServer::acceptConnections()
{
    while (server.hasPendingConnections())
    {
        QTcpSocket *socket = server.nextPendingConnection();
        if (socket == nullptr)
            continue;

        requestBuffers.insert(socket, QByteArray());
        QObject::connect(socket, &QTcpSocket::readyRead,
                         [this, socket]() { readRequest(socket); });
        QObject::connect(socket, &QTcpSocket::disconnected, [this, socket]() {
            requestBuffers.remove(socket);
            socket->deleteLater();
        });
    }
}

void LocalWebServer::readRequest(QTcpSocket *socket)
{
    if (!requestBuffers.contains(socket))
        return;

    QByteArray &buffer = requestBuffers[socket];
    buffer.append(socket->readAll());
    if (buffer.size() > MAX_REQUEST_BYTES)
    {
        requestBuffers.remove(socket);
        sendJson(socket, 413, QJsonDocument(errorJson(
                                      QStringLiteral("Request is too large.")))
                                  .toJson(QJsonDocument::Compact));
        return;
    }

    const qsizetype headerEnd = buffer.indexOf("\r\n\r\n");
    if (headerEnd < 0)
        return;

    const QByteArray header = buffer.left(headerEnd);
    qsizetype contentLength = 0;
    const QList<QByteArray> lines = header.split('\n');
    for (qsizetype i = 1; i < lines.size(); ++i)
    {
        const QByteArray line = lines.at(i).trimmed();
        const qsizetype separator = line.indexOf(':');
        if (separator > 0 &&
            line.left(separator).trimmed().toLower() == "content-length")
        {
            bool ok = false;
            contentLength = line.mid(separator + 1).trimmed().toLongLong(&ok);
            if (!ok || contentLength < 0)
            {
                requestBuffers.remove(socket);
                sendJson(socket, 400, QJsonDocument(errorJson(
                                          QStringLiteral("Invalid request length.")))
                                      .toJson(QJsonDocument::Compact));
                return;
            }
        }
    }

    const qsizetype requestEnd = headerEnd + 4 + contentLength;
    if (requestEnd > MAX_REQUEST_BYTES)
    {
        requestBuffers.remove(socket);
        sendJson(socket, 413, QJsonDocument(errorJson(
                                  QStringLiteral("Request is too large.")))
                              .toJson(QJsonDocument::Compact));
        return;
    }
    if (buffer.size() < requestEnd)
        return;

    const QByteArray completeRequest = buffer.left(requestEnd);
    requestBuffers.remove(socket);
    processRequest(socket, completeRequest);
}

void LocalWebServer::processRequest(QTcpSocket *socket,
                                   const QByteArray &request)
{
    const qsizetype headerEnd = request.indexOf("\r\n\r\n");
    if (headerEnd < 0)
    {
        sendJson(socket, 400, QJsonDocument(errorJson(
                                  QStringLiteral("Malformed HTTP request.")))
                              .toJson(QJsonDocument::Compact));
        return;
    }

    const QByteArray firstLine = request.left(request.indexOf("\r\n"));
    const QList<QByteArray> requestParts = firstLine.split(' ');
    if (requestParts.size() < 2)
    {
        sendJson(socket, 400, QJsonDocument(errorJson(
                                  QStringLiteral("Malformed HTTP request line.")))
                              .toJson(QJsonDocument::Compact));
        return;
    }

    const QByteArray method = requestParts.at(0);
    const QUrl url = QUrl::fromEncoded(requestParts.at(1));
    const QString path = url.path();
    const QByteArray body = request.mid(headerEnd + 4);
    QByteArray hostHeader;
    QByteArray originHeader;
    const QList<QByteArray> headerLines = request.left(headerEnd).split('\n');
    for (qsizetype i = 1; i < headerLines.size(); ++i)
    {
        const QByteArray line = headerLines.at(i).trimmed();
        const qsizetype separator = line.indexOf(':');
        if (separator <= 0)
            continue;
        const QByteArray name = line.left(separator).trimmed().toLower();
        if (name == "host")
            hostHeader = line.mid(separator + 1).trimmed().toLower();
        else if (name == "origin")
            originHeader = line.mid(separator + 1).trimmed();
    }

    const QByteArray localAddress =
        QByteArray("127.0.0.1:") + QByteArray::number(port());
    const QByteArray localHost =
        QByteArray("localhost:") + QByteArray::number(port());
    if (hostHeader != localAddress && hostHeader != localHost)
    {
        sendJson(socket, 403, QJsonDocument(errorJson(
                                  QStringLiteral("Requests must target this local server.")))
                              .toJson(QJsonDocument::Compact));
        return;
    }
    if (!originHeader.isEmpty())
    {
        const QUrl origin(QString::fromUtf8(originHeader));
        if (origin.scheme() != QStringLiteral("http") ||
            (origin.host() != QStringLiteral("127.0.0.1") &&
             origin.host() != QStringLiteral("localhost")) ||
            origin.port(-1) != port())
        {
            sendJson(socket, 403, QJsonDocument(errorJson(
                                      QStringLiteral("Cross-origin requests are not allowed.")))
                                  .toJson(QJsonDocument::Compact));
            return;
        }
    }

    if (method == "GET" &&
        (path == QStringLiteral("/") || path == QStringLiteral("/index.html") ||
         path == QStringLiteral("/styles.css") || path == QStringLiteral("/app.js")))
    {
        const QString resourcePath =
            path == QStringLiteral("/") ? QStringLiteral(":/web/index.html")
                                        : QStringLiteral(":/web") + path;
        QFile resource(resourcePath);
        if (!resource.open(QIODevice::ReadOnly))
        {
            sendJson(socket, 500, QJsonDocument(errorJson(
                                      QStringLiteral("The web interface resource is missing.")))
                                  .toJson(QJsonDocument::Compact));
            return;
        }
        const QByteArray contentType =
            path.endsWith(QStringLiteral(".css"))
                ? QByteArray("text/css; charset=utf-8")
                : (path.endsWith(QStringLiteral(".js"))
                       ? QByteArray("text/javascript; charset=utf-8")
                       : QByteArray("text/html; charset=utf-8"));
        sendText(socket, 200, resource.readAll(), contentType);
        return;
    }

    if (method == "GET" && path == QStringLiteral("/api/state"))
    {
        sendJson(socket, 200, stateJson());
        return;
    }

    if (method == "GET" && path == QStringLiteral("/api/search"))
    {
        const QString registration =
            QUrlQuery(url).queryItemValue(QStringLiteral("registration")).trimmed();
        ParkedNode *found =
            parking.searchVehicle(registration.toStdString());
        QJsonObject result;
        result.insert(QStringLiteral("found"), found != nullptr);
        if (found != nullptr)
            result.insert(QStringLiteral("vehicle"), vehicleJson(found->vehicle));
        sendJson(socket, 200,
                 QJsonDocument(result).toJson(QJsonDocument::Compact));
        return;
    }

    if (method == "POST")
    {
        QJsonParseError parseError;
        const QJsonDocument document = QJsonDocument::fromJson(body, &parseError);
        if (parseError.error != QJsonParseError::NoError ||
            !document.isObject())
        {
            sendJson(socket, 400, QJsonDocument(errorJson(
                                      QStringLiteral("Request body must be a JSON object.")))
                                  .toJson(QJsonDocument::Compact));
            return;
        }
        const QJsonObject payload = document.object();

        if (path == QStringLiteral("/api/vehicles"))
        {
            const QString registration =
                payload.value(QStringLiteral("registration")).toString().trimmed();
            const QString owner = payload.value(QStringLiteral("owner")).toString().trimmed();
            const QString type = payload.value(QStringLiteral("type")).toString().trimmed();
            if (registration.isEmpty() || owner.isEmpty() || type.isEmpty())
            {
                sendJson(socket, 400, QJsonDocument(errorJson(
                                          QStringLiteral("Registration, owner, and vehicle type are required.")))
                                      .toJson(QJsonDocument::Compact));
                return;
            }
            if (parking.isDuplicateRegistration(registration.toStdString()))
            {
                sendJson(socket, 409, QJsonDocument(errorJson(
                                          QStringLiteral("That registration is already parked or waiting.")))
                                      .toJson(QJsonDocument::Compact));
                return;
            }

            const int waitingBefore = parking.waitingCount();
            const bool parked = parking.parkVehicle(registration.toStdString(),
                                                    owner.toStdString(),
                                                    type.toStdString());
            const bool queued = !parked && parking.waitingCount() > waitingBefore;
            if (!parked && !queued)
            {
                sendJson(socket, 400, QJsonDocument(errorJson(
                                          QStringLiteral("Vehicle details were rejected.")))
                                      .toJson(QJsonDocument::Compact));
                return;
            }
            QString error;
            if (!saveSnapshot(&error))
            {
                sendJson(socket, 500, QJsonDocument(errorJson(error))
                                          .toJson(QJsonDocument::Compact));
                return;
            }
            QJsonObject result;
            result.insert(QStringLiteral("message"),
                          parked ? QStringLiteral("Vehicle parked successfully.")
                                 : QStringLiteral("Parking full; vehicle added to the waiting queue."));
            result.insert(QStringLiteral("queued"), queued);
            sendJson(socket, queued ? 202 : 200,
                     QJsonDocument(result).toJson(QJsonDocument::Compact));
            return;
        }

        if (path == QStringLiteral("/api/vehicles/exit"))
        {
            const QString registration =
                payload.value(QStringLiteral("registration")).toString().trimmed();
            if (registration.isEmpty())
            {
                sendJson(socket, 400, QJsonDocument(errorJson(
                                          QStringLiteral("Registration is required.")))
                                      .toJson(QJsonDocument::Compact));
                return;
            }
            if (!parking.exitVehicle(registration.toStdString()))
            {
                sendJson(socket, 404, QJsonDocument(errorJson(
                                          QStringLiteral("No parked vehicle has that registration.")))
                                      .toJson(QJsonDocument::Compact));
                return;
            }
            HistoryNode *latest = parking.historyRecords();
            QString error;
            if (!saveSnapshot(&error))
            {
                sendJson(socket, 500, QJsonDocument(errorJson(error))
                                          .toJson(QJsonDocument::Compact));
                return;
            }
            QJsonObject result;
            result.insert(QStringLiteral("message"),
                          QStringLiteral("Vehicle exited. The next waiting vehicle receives the freed slot."));
            if (latest != nullptr)
            {
                result.insert(QStringLiteral("registration"),
                              QString::fromStdString(latest->registration));
                result.insert(QStringLiteral("fee"), static_cast<qint64>(latest->fee));
                result.insert(QStringLiteral("exitTime"), timestamp(latest->exitTime));
            }
            sendJson(socket, 200,
                     QJsonDocument(result).toJson(QJsonDocument::Compact));
            return;
        }

        if (path == QStringLiteral("/api/sort"))
        {
            const QString by = payload.value(QStringLiteral("by")).toString();
            if (by == QStringLiteral("registration"))
                parking.sortParkedVehiclesByRegistration();
            else if (by == QStringLiteral("entryTime"))
                parking.sortParkedVehiclesByParkingTime();
            else if (by == QStringLiteral("slot"))
                parking.sortParkedVehiclesBySlot();
            else
            {
                sendJson(socket, 400, QJsonDocument(errorJson(
                                          QStringLiteral("Choose registration, entryTime, or slot.")))
                                      .toJson(QJsonDocument::Compact));
                return;
            }
            sendJson(socket, 200, stateJson());
            return;
        }

        if (path == QStringLiteral("/api/settings"))
        {
            const int capacity =
                payload.value(QStringLiteral("capacity")).toInt(-1);
            const int firstRate =
                payload.value(QStringLiteral("firstRate")).toInt(-1);
            const int additionalRate =
                payload.value(QStringLiteral("additionalRate")).toInt(-1);
            if (capacity < 1 || capacity > MAX_PARKING_CAPACITY ||
                firstRate < 0 || additionalRate < 0)
            {
                sendJson(socket, 400, QJsonDocument(errorJson(
                                          QStringLiteral("Capacity must be 1–20 and rates cannot be negative.")))
                                      .toJson(QJsonDocument::Compact));
                return;
            }
            if (!parking.setCapacity(capacity) ||
                !parking.setFeeRates(firstRate, additionalRate))
            {
                sendJson(socket, 400, QJsonDocument(errorJson(
                                          QStringLiteral("Capacity cannot be lower than an occupied slot; rates are invalid.")))
                                      .toJson(QJsonDocument::Compact));
                return;
            }
            QString error;
            if (!saveSnapshot(&error))
            {
                sendJson(socket, 500, QJsonDocument(errorJson(error))
                                          .toJson(QJsonDocument::Compact));
                return;
            }
            sendJson(socket, 200, stateJson());
            return;
        }

        sendJson(socket, 404, QJsonDocument(errorJson(
                                  QStringLiteral("API route not found.")))
                              .toJson(QJsonDocument::Compact));
        return;
    }

    if (method != "GET")
    {
        sendJson(socket, 405, QJsonDocument(errorJson(
                                  QStringLiteral("Only GET and POST are supported.")))
                              .toJson(QJsonDocument::Compact));
        return;
    }
    sendJson(socket, 404, QJsonDocument(errorJson(
                              QStringLiteral("Page not found.")))
                          .toJson(QJsonDocument::Compact));
}

void LocalWebServer::sendJson(QTcpSocket *socket, int statusCode,
                              const QByteArray &body)
{
    sendText(socket, statusCode, body, "application/json; charset=utf-8");
}

void LocalWebServer::sendText(QTcpSocket *socket, int statusCode,
                              const QByteArray &body,
                              const QByteArray &contentType)
{
    QByteArray response = "HTTP/1.1 ";
    response += QByteArray::number(statusCode) + " " + statusText(statusCode) + "\r\n";
    response += "Content-Type: " + contentType + "\r\n";
    response += "Content-Length: " + QByteArray::number(body.size()) + "\r\n";
    response += "Connection: close\r\n";
    response += "X-Content-Type-Options: nosniff\r\n";
    response += "Content-Security-Policy: default-src 'self'; style-src 'self' 'unsafe-inline'; "
                "script-src 'self'; connect-src 'self'; img-src 'self' data:\r\n";
    response += "Cache-Control: no-store\r\n\r\n";
    response += body;
    socket->write(response);
    socket->disconnectFromHost();
}

QByteArray LocalWebServer::stateJson() const
{
    QJsonObject state;
    state.insert(QStringLiteral("capacity"), parking.capacity());
    state.insert(QStringLiteral("parkedCount"), parking.parkedCount());
    state.insert(QStringLiteral("availableCount"), parking.availableSlotCount());
    state.insert(QStringLiteral("waitingCount"), parking.waitingCount());
    state.insert(QStringLiteral("firstRate"),
                 static_cast<qint64>(parking.firstHourRate()));
    state.insert(QStringLiteral("additionalRate"),
                 static_cast<qint64>(parking.additionalHourRate()));

    QJsonArray slotArray;
    const ParkingSlot *slotData = parking.parkingSlots();
    for (int i = 0; i < parking.capacity(); ++i)
    {
        QJsonObject item;
        item.insert(QStringLiteral("number"), slotData[i].slotNumber);
        item.insert(QStringLiteral("occupied"), slotData[i].occupied);
        for (ParkedNode *node = parking.parkedVehicles();
             node != nullptr; node = node->next)
        {
            if (node->vehicle.slotNumber == slotData[i].slotNumber)
            {
                item.insert(QStringLiteral("registration"),
                            QString::fromStdString(node->vehicle.registration));
                break;
            }
        }
        slotArray.append(item);
    }
    state.insert(QStringLiteral("slots"), slotArray);

    QJsonArray vehicles;
    for (ParkedNode *node = parking.parkedVehicles();
         node != nullptr; node = node->next)
        vehicles.append(vehicleJson(node->vehicle));
    state.insert(QStringLiteral("vehicles"), vehicles);

    QJsonArray waiting;
    int position = 1;
    for (WaitingNode *node = parking.waitingVehicles();
         node != nullptr; node = node->next, ++position)
    {
        QJsonObject item;
        item.insert(QStringLiteral("position"), position);
        item.insert(QStringLiteral("registration"),
                    QString::fromStdString(node->registration));
        item.insert(QStringLiteral("owner"),
                    QString::fromStdString(node->ownerName));
        item.insert(QStringLiteral("type"),
                    QString::fromStdString(node->vehicleType));
        waiting.append(item);
    }
    state.insert(QStringLiteral("waiting"), waiting);

    QJsonArray history;
    qint64 revenue = 0;
    for (HistoryNode *node = parking.historyRecords();
         node != nullptr; node = node->next)
    {
        QJsonObject item;
        item.insert(QStringLiteral("registration"),
                    QString::fromStdString(node->registration));
        item.insert(QStringLiteral("owner"),
                    QString::fromStdString(node->ownerName));
        item.insert(QStringLiteral("type"),
                    QString::fromStdString(node->vehicleType));
        item.insert(QStringLiteral("slot"), node->slotNumber);
        item.insert(QStringLiteral("entryTime"), timestamp(node->entryTime));
        item.insert(QStringLiteral("exitTime"), timestamp(node->exitTime));
        item.insert(QStringLiteral("fee"), static_cast<qint64>(node->fee));
        history.append(item);
        revenue += static_cast<qint64>(node->fee);
    }
    state.insert(QStringLiteral("history"), history);
    state.insert(QStringLiteral("revenue"), revenue);
    return QJsonDocument(state).toJson(QJsonDocument::Compact);
}

bool LocalWebServer::saveSnapshot(QString *errorMessage)
{
    if (database.saveSnapshot(parking, errorMessage))
        return true;

    QString restoreError;
    if (!database.loadInto(parking, &restoreError) && errorMessage != nullptr)
        *errorMessage += QStringLiteral("\nRestoring saved state also failed: ") +
                         restoreError;
    return false;
}
