#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <deque>

class QTcpServer;
class QTcpSocket;

// Localhost-only overlay widget server for OBS/TikTok Studio browser sources.
//
//  - Binds ONLY to QHostAddress::LocalHost, port 0 (OS-chosen random port).
//  - Every request must carry the per-session token (?t=<token>), generated
//    fresh on each start() with QUuid. Wrong/missing token -> 403.
//  - GET /w/<widget-id>?t=token  -> bundled HTML from :/overlay/<id>.html
//    with a strict Content-Security-Policy. Unknown widget -> 404.
//  - GET /events?t=token&since=N -> JSON {"events":[...],"leaderboard":...,
//    "next":<seq>} built from event JSON strings pushed by AppController
//    (core LiveEvent toJson output) plus the latest leaderboard snapshot.
//  - Unknown paths -> 404. No eval, no directory listing, no file access
//    outside the compiled-in resources.
class OverlayServer : public QObject {
    Q_OBJECT
public:
    explicit OverlayServer(QObject* parent = nullptr);
    ~OverlayServer() override;

    bool start(QString& error);
    void stop();
    bool isRunning() const;
    quint16 port() const;
    QString token() const { return m_token; }
    QString widgetUrl(const QString& widgetId) const;
    QString eventsUrl() const;

    // Widget ids with bundled HTML in resources (:/overlay/<id>.html).
    static QStringList knownWidgetIds();

    // Store one event JSON object string (bounded deque, oldest dropped).
    void pushEventJson(quint64 sequence, const QString& eventJson);
    void setLeaderboardJson(const QString& leaderboardJson);
    void setViewerCount(qint64 viewerCount) { m_viewerCount = viewerCount < 0 ? 0 : viewerCount; }
    void clearEvents();

private slots:
    void onNewConnection();

private:
    void handleSocket(QTcpSocket* socket);
    void respond(QTcpSocket* socket, int status, const QByteArray& contentType,
                 const QByteArray& body, const QByteArray& extraHeaders = QByteArray());

    QTcpServer* m_server = nullptr;
    QString m_token;
    std::deque<std::pair<quint64, QString>> m_events;
    qint64 m_viewerCount = 0;
    QString m_leaderboardJson = QStringLiteral("{\"gifters\":[],\"likers\":[]}");
    static constexpr std::size_t kMaxEvents = 200;
};
