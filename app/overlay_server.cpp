#include "overlay_server.hpp"

#include <QFile>
#include <QHostAddress>
#include <QTcpServer>
#include <QTcpSocket>
#include <QUrl>
#include <QUrlQuery>
#include <QUuid>

namespace {
// Strict CSP for bundled widget pages: no remote code, no framing tricks.
// Inline style/script are required by the self-contained widget HTML;
// network access is limited to this same localhost origin (the /events
// poll), images may be https/data (real avatars when a provider sends them).
const char* kCsp =
    "default-src 'none'; style-src 'unsafe-inline'; script-src 'unsafe-inline'; "
    "connect-src 'self'; img-src https: data:; base-uri 'none'; form-action 'none'";
} // namespace

OverlayServer::OverlayServer(QObject* parent) : QObject(parent) {}
OverlayServer::~OverlayServer() { stop(); }

QStringList OverlayServer::knownWidgetIds() {
    return {QStringLiteral("recent-follower"), QStringLiteral("recent-gift"),
            QStringLiteral("top-gifters"),     QStringLiteral("top-likers"),
            QStringLiteral("gift-goal"),       QStringLiteral("chat-box"),
            QStringLiteral("countdown"),       QStringLiteral("social-links"),
            QStringLiteral("viewer-count"),    QStringLiteral("event-feed")};
}

bool OverlayServer::start(QString& error) {
    if (isRunning())
        return true;
    if (m_server == nullptr) {
        m_server = new QTcpServer(this);
        connect(m_server, &QTcpServer::newConnection, this, &OverlayServer::onNewConnection);
    }
    m_token = QUuid::createUuid().toString(QUuid::WithoutBraces);
    if (!m_server->listen(QHostAddress::LocalHost, 0)) {
        error = m_server->errorString();
        m_token.clear();
        return false;
    }
    error.clear();
    return true;
}

void OverlayServer::stop() {
    if (m_server != nullptr && m_server->isListening())
        m_server->close();
    m_token.clear();
}

bool OverlayServer::isRunning() const {
    return m_server != nullptr && m_server->isListening();
}

quint16 OverlayServer::port() const {
    return isRunning() ? m_server->serverPort() : 0;
}

QString OverlayServer::widgetUrl(const QString& widgetId) const {
    if (!isRunning())
        return QString();
    return QStringLiteral("http://127.0.0.1:%1/w/%2?t=%3")
        .arg(port())
        .arg(widgetId, m_token);
}

QString OverlayServer::eventsUrl() const {
    if (!isRunning())
        return QString();
    return QStringLiteral("http://127.0.0.1:%1/events?t=%2").arg(port()).arg(m_token);
}

void OverlayServer::pushEventJson(quint64 sequence, const QString& eventJson) {
    if (eventJson.isEmpty())
        return;
    m_events.emplace_back(sequence, eventJson);
    while (m_events.size() > kMaxEvents)
        m_events.pop_front();
}

void OverlayServer::setLeaderboardJson(const QString& leaderboardJson) {
    if (!leaderboardJson.isEmpty())
        m_leaderboardJson = leaderboardJson;
}

void OverlayServer::clearEvents() { m_events.clear(); }

void OverlayServer::onNewConnection() {
    while (m_server != nullptr && m_server->hasPendingConnections()) {
        QTcpSocket* socket = m_server->nextPendingConnection();
        if (socket == nullptr)
            continue;
        connect(socket, &QTcpSocket::readyRead, this, [this, socket]() { handleSocket(socket); });
        connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
    }
}

void OverlayServer::respond(QTcpSocket* socket, int status, const QByteArray& contentType,
                            const QByteArray& body, const QByteArray& extraHeaders) {
    const char* text = status == 200   ? "OK"
                       : status == 403 ? "Forbidden"
                       : status == 404 ? "Not Found"
                       : status == 405 ? "Method Not Allowed"
                                       : "Error";
    QByteArray head = "HTTP/1.1 " + QByteArray::number(status) + ' ' + text + "\r\n";
    head += "Content-Type: " + contentType + "\r\n";
    head += "Content-Length: " + QByteArray::number(body.size()) + "\r\n";
    head += "Cache-Control: no-store\r\n";
    head += "X-Content-Type-Options: nosniff\r\n";
    head += extraHeaders;
    head += "Connection: close\r\n\r\n";
    socket->write(head);
    socket->write(body);
    socket->disconnectFromHost();
}

void OverlayServer::handleSocket(QTcpSocket* socket) {
    QByteArray request = socket->property("dzBuffer").toByteArray() + socket->readAll();
    const int lineEnd = request.indexOf("\r\n");
    if (lineEnd < 0) {
        if (request.size() > 8192)
            respond(socket, 404, "text/plain; charset=utf-8", "Not found");
        else
            socket->setProperty("dzBuffer", request); // wait for full request line
        return;
    }
    socket->setProperty("dzBuffer", QByteArray());
    const QList<QByteArray> parts = request.left(lineEnd).split(' ');
    if (parts.size() < 2) {
        respond(socket, 404, "text/plain; charset=utf-8", "Not found");
        return;
    }
    if (parts.at(0) != "GET") {
        respond(socket, 405, "text/plain; charset=utf-8", "Method not allowed");
        return;
    }
    const QUrl url = QUrl::fromEncoded(parts.at(1));
    const QUrlQuery query(url);
    const QString path = url.path();

    if (m_token.isEmpty() || query.queryItemValue(QStringLiteral("t")) != m_token) {
        respond(socket, 403, "text/plain; charset=utf-8", "Forbidden");
        return;
    }

    if (path == QStringLiteral("/events")) {
        bool ok = false;
        const quint64 since = query.queryItemValue(QStringLiteral("since")).toULongLong(&ok);
        QStringList items;
        quint64 next = ok ? since : 0;
        for (const auto& entry : m_events) {
            if (!ok || entry.first > since)
                items.append(entry.second);
            if (entry.first > next)
                next = entry.first;
        }
        const QString body =
            QStringLiteral("{\"events\":[%1],\"leaderboard\":%2,\"viewerCount\":%3,\"next\":%4}")
                .arg(items.join(QLatin1Char(',')))
                .arg(m_leaderboardJson)
                .arg(m_viewerCount)
                .arg(next);
        respond(socket, 200, "application/json; charset=utf-8", body.toUtf8());
        return;
    }

    if (path.startsWith(QStringLiteral("/w/"))) {
        const QString widgetId = path.mid(3);
        if (!knownWidgetIds().contains(widgetId)) {
            respond(socket, 404, "text/plain; charset=utf-8", "Unknown widget");
            return;
        }
        QFile file(QStringLiteral(":/overlay/%1.html").arg(widgetId));
        if (!file.open(QIODevice::ReadOnly)) {
            respond(socket, 404, "text/plain; charset=utf-8", "Widget resource missing");
            return;
        }
        const QByteArray html = file.readAll();
        const QByteArray headers =
            QByteArray("Content-Security-Policy: ") + kCsp + "\r\n";
        respond(socket, 200, "text/html; charset=utf-8", html, headers);
        return;
    }

    respond(socket, 404, "text/plain; charset=utf-8", "Not found");
}
