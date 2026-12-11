#pragma once

#include "app_event.hpp"
#include "engine/obs_engine.hpp"
#include "event_providers.hpp"
#include "overlay_server.hpp"
#include "system_monitor.hpp"

#include "dz/alerts.hpp"
#include "dz/leaderboard.hpp"
#include "dz/logging.hpp"
#include "dz/output_paths.hpp"
#include "dz/performance.hpp"
#include "dz/scenes.hpp"
#include "dz/settings.hpp"

#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QVariantList>
#include <deque>

// Single QML-facing controller, exposed to QML as context property "app".
//
// Honesty rules enforced here:
//  - isLive/isRecording only become true if the engine actually starts an
//    output (it cannot in this build), never faked.
//  - The stream key lives only in Windows Credential Manager; it is never
//    a Q_PROPERTY, never persisted to QSettings/files, never logged, and
//    only a masked placeholder is shown.
//  - Chat/leaderboard/alerts contain only events that actually arrived;
//    test events are labeled TEST and kept off the real leaderboard.
//  - No TikTok password is ever requested; account linking needs an
//    Auth Broker + TikTok approval and reports that state plainly.
class AppController : public QObject {
    Q_OBJECT

    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY languageChanged)
    Q_PROPERTY(bool rtl READ rtl NOTIFY languageChanged)
    Q_PROPERTY(QString theme READ theme WRITE setTheme NOTIFY themeChanged)
    Q_PROPERTY(bool performanceMode READ performanceMode WRITE setPerformanceMode NOTIFY performanceModeChanged)
    Q_PROPERTY(double glassOpacity READ glassOpacity WRITE setGlassOpacity NOTIFY settingsChanged)
    Q_PROPERTY(QString currentPage READ currentPage WRITE setCurrentPage NOTIFY currentPageChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusMessageChanged)

    Q_PROPERTY(QVariantList capabilities READ capabilities NOTIFY capabilitiesChanged)
    Q_PROPERTY(QVariantList outputPaths READ outputPaths NOTIFY outputPathsChanged)
    Q_PROPERTY(QString recommendedPath READ recommendedPath NOTIFY outputPathsChanged)
    Q_PROPERTY(QString selectedOutputPath READ selectedOutputPath NOTIFY outputPathsChanged)

    Q_PROPERTY(QVariantList scenes READ scenes NOTIFY scenesChanged)
    Q_PROPERTY(QString activeSceneId READ activeSceneId NOTIFY scenesChanged)
    Q_PROPERTY(QVariantList activeSources READ activeSources NOTIFY scenesChanged)

    Q_PROPERTY(int canvasWidth READ canvasWidth WRITE setCanvasWidth NOTIFY settingsChanged)
    Q_PROPERTY(int canvasHeight READ canvasHeight WRITE setCanvasHeight NOTIFY settingsChanged)
    Q_PROPERTY(int fps READ fps WRITE setFps NOTIFY settingsChanged)
    Q_PROPERTY(int videoBitrateKbps READ videoBitrateKbps WRITE setVideoBitrateKbps NOTIFY settingsChanged)
    Q_PROPERTY(int audioBitrateKbps READ audioBitrateKbps WRITE setAudioBitrateKbps NOTIFY settingsChanged)
    Q_PROPERTY(QString encoder READ encoder WRITE setEncoder NOTIFY settingsChanged)
    Q_PROPERTY(QString authBrokerUrl READ authBrokerUrl WRITE setAuthBrokerUrl NOTIFY settingsChanged)
    Q_PROPERTY(bool communityProviderEnabled READ communityProviderEnabled WRITE setCommunityProviderEnabled NOTIFY settingsChanged)
    Q_PROPERTY(QString communityWarning READ communityWarning NOTIFY languageChanged)
    Q_PROPERTY(bool overlayEnabled READ overlayEnabled WRITE setOverlayEnabled NOTIFY settingsChanged)
    Q_PROPERTY(QString recordingPath READ recordingPath WRITE setRecordingPath NOTIFY settingsChanged)
    Q_PROPERTY(QString recordingFormat READ recordingFormat WRITE setRecordingFormat NOTIFY settingsChanged)
    Q_PROPERTY(int alertCooldownMs READ alertCooldownMs WRITE setAlertCooldownMs NOTIFY settingsChanged)
    Q_PROPERTY(QStringList settingsErrors READ settingsErrors NOTIFY settingsChanged)

    Q_PROPERTY(QString rtmpUrl READ rtmpUrl WRITE setRtmpUrl NOTIFY rtmpChanged)
    Q_PROPERTY(bool hasStreamKey READ hasStreamKey NOTIFY rtmpChanged)
    Q_PROPERTY(QString maskedStreamKey READ maskedStreamKey NOTIFY rtmpChanged)
    Q_PROPERTY(bool credentialStoreAvailable READ credentialStoreAvailable CONSTANT)
    Q_PROPERTY(QVariantList preflight READ preflight NOTIFY preflightChanged)

    Q_PROPERTY(bool isLive READ isLive NOTIFY streamStateChanged)
    Q_PROPERTY(bool isRecording READ isRecording NOTIFY streamStateChanged)
    Q_PROPERTY(QString streamStatus READ streamStatus NOTIFY streamStateChanged)
    Q_PROPERTY(QString recordingStatus READ recordingStatus NOTIFY streamStateChanged)
    Q_PROPERTY(QString engineState READ engineState NOTIFY streamStateChanged)
    Q_PROPERTY(QString engineReason READ engineReason NOTIFY streamStateChanged)
    Q_PROPERTY(QString engineVersion READ engineVersion NOTIFY streamStateChanged)

    Q_PROPERTY(QVariantList chatMessages READ chatMessages NOTIFY chatChanged)
    Q_PROPERTY(QVariantList alerts READ alerts NOTIFY alertsChanged)
    Q_PROPERTY(QVariantList topGifters READ topGifters NOTIFY leaderboardChanged)
    Q_PROPERTY(QVariantList topLikers READ topLikers NOTIFY leaderboardChanged)
    Q_PROPERTY(qint64 viewerCount READ viewerCount NOTIFY viewerCountChanged)

    Q_PROPERTY(bool perfValid READ perfValid NOTIFY performanceChanged)
    Q_PROPERTY(double cpuPercent READ cpuPercent NOTIFY performanceChanged)
    Q_PROPERTY(double processCpuPercent READ processCpuPercent NOTIFY performanceChanged)
    Q_PROPERTY(double memoryPercent READ memoryPercent NOTIFY performanceChanged)
    Q_PROPERTY(double usedMemoryMb READ usedMemoryMb NOTIFY performanceChanged)
    Q_PROPERTY(double totalMemoryMb READ totalMemoryMb NOTIFY performanceChanged)
    Q_PROPERTY(QVariantList perfHistory READ perfHistory NOTIFY performanceChanged)

    Q_PROPERTY(QStringList diagnostics READ diagnostics NOTIFY diagnosticsChanged)
    Q_PROPERTY(bool overlayRunning READ overlayRunning NOTIFY overlayChanged)
    Q_PROPERTY(QString overlayEventsUrl READ overlayEventsUrl NOTIFY overlayChanged)
    Q_PROPERTY(QVariantList widgets READ widgets NOTIFY overlayChanged)

    Q_PROPERTY(QString accountState READ accountState NOTIFY accountChanged)
    Q_PROPERTY(QString accountReason READ accountReason NOTIFY accountChanged)
    Q_PROPERTY(QString qrState READ qrState NOTIFY accountChanged)

public:
    explicit AppController(QObject* parent = nullptr);
    ~AppController() override;

    // Localization: core dz::core::tr first, app fallback table second.
    Q_INVOKABLE QString tr(const QString& key) const;

    QString language() const;
    void setLanguage(const QString& code);
    bool rtl() const;
    QString theme() const { return QString::fromStdString(m_settings.theme); }
    void setTheme(const QString& theme);
    bool performanceMode() const { return m_settings.performanceMode; }
    void setPerformanceMode(bool enabled);
    double glassOpacity() const { return m_settings.glassOpacity; }
    void setGlassOpacity(double value);
    QString currentPage() const { return m_currentPage; }
    void setCurrentPage(const QString& page);
    QString statusMessage() const { return m_statusMessage; }

    QVariantList capabilities() const { return m_capabilities; }
    QVariantList outputPaths() const { return m_outputPaths; }
    QString recommendedPath() const { return m_recommendedPath; }
    QString selectedOutputPath() const { return m_selectedOutputPath; }
    Q_INVOKABLE void selectOutputPath(const QString& letter);
    Q_INVOKABLE void refreshCapabilities();

    QVariantList scenes() const;
    QString activeSceneId() const;
    QVariantList activeSources() const;
    Q_INVOKABLE void addScene(const QString& name);
    Q_INVOKABLE void renameScene(const QString& sceneId, const QString& name);
    Q_INVOKABLE void removeScene(const QString& sceneId);
    Q_INVOKABLE void setActiveScene(const QString& sceneId);
    Q_INVOKABLE void addSource(const QString& kind);
    Q_INVOKABLE void toggleSourceVisible(const QString& sourceId);
    Q_INVOKABLE void removeSource(const QString& sourceId);

    int canvasWidth() const { return m_settings.canvasWidth; }
    void setCanvasWidth(int v);
    int canvasHeight() const { return m_settings.canvasHeight; }
    void setCanvasHeight(int v);
    int fps() const { return m_settings.fps; }
    void setFps(int v);
    int videoBitrateKbps() const { return m_settings.videoBitrateKbps; }
    void setVideoBitrateKbps(int v);
    int audioBitrateKbps() const { return m_settings.audioBitrateKbps; }
    void setAudioBitrateKbps(int v);
    QString encoder() const { return QString::fromStdString(m_settings.encoder); }
    void setEncoder(const QString& v);
    QString authBrokerUrl() const { return QString::fromStdString(m_settings.authBrokerUrl); }
    void setAuthBrokerUrl(const QString& v);
    bool communityProviderEnabled() const { return m_settings.communityProviderEnabled; }
    void setCommunityProviderEnabled(bool enabled);
    QString communityWarning() const;
    bool overlayEnabled() const { return m_settings.overlayEnabled; }
    void setOverlayEnabled(bool enabled);
    QString recordingPath() const { return QString::fromStdString(m_settings.recordingPath); }
    void setRecordingPath(const QString& v);
    QString recordingFormat() const { return QString::fromStdString(m_settings.recordingFormat); }
    void setRecordingFormat(const QString& v);
    int alertCooldownMs() const { return static_cast<int>(m_settings.alertCooldownMs); }
    void setAlertCooldownMs(int v);
    QStringList settingsErrors() const;
    Q_INVOKABLE void saveSettings();

    QString rtmpUrl() const { return m_rtmpUrl; }
    void setRtmpUrl(const QString& url);
    bool hasStreamKey() const { return m_hasStreamKey; }
    QString maskedStreamKey() const;
    bool credentialStoreAvailable() const;
    QVariantList preflight() const { return m_preflight; }
    Q_INVOKABLE bool saveStreamKey(const QString& key);
    Q_INVOKABLE void clearStreamKey();
    Q_INVOKABLE void refreshPreflight();

    bool isLive() const { return m_isLive; }
    bool isRecording() const { return m_isRecording; }
    QString streamStatus() const { return m_streamStatus; }
    QString recordingStatus() const { return m_recordingStatus; }
    QString engineState() const;
    QString engineReason() const { return m_engine.reason(); }
    QString engineVersion() const { return m_engine.versionString(); }
    Q_INVOKABLE void startStream();
    Q_INVOKABLE void stopStream();
    Q_INVOKABLE void startRecording();
    Q_INVOKABLE void stopRecording();

    QVariantList chatMessages() const { return m_chatMessages; }
    QVariantList alerts() const { return m_alerts; }
    QVariantList topGifters() const;
    QVariantList topLikers() const;
    qint64 viewerCount() const { return m_viewerCount; }
    Q_INVOKABLE void generateTestEvent(const QString& kind);
    Q_INVOKABLE void clearChat();
    Q_INVOKABLE void dismissAlert();
    Q_INVOKABLE void clearAlerts();

    bool perfValid() const { return m_perfValid; }
    double cpuPercent() const { return m_cpuPercent; }
    double processCpuPercent() const { return m_processCpuPercent; }
    double memoryPercent() const { return m_memoryPercent; }
    double usedMemoryMb() const { return m_usedMemoryMb; }
    double totalMemoryMb() const { return m_totalMemoryMb; }
    QVariantList perfHistory() const;
    Q_INVOKABLE void refreshPerformance();

    QStringList diagnostics() const { return m_diagnostics; }
    Q_INVOKABLE void copyText(const QString& text);
    Q_INVOKABLE void copyDiagnostics();

    bool overlayRunning() const { return m_overlay.isRunning(); }
    QString overlayEventsUrl() const { return m_overlay.eventsUrl(); }
    QVariantList widgets() const;
    Q_INVOKABLE void startOverlay();
    Q_INVOKABLE void stopOverlay();
    Q_INVOKABLE QString widgetUrl(const QString& widgetId) const;

    QString accountState() const { return QStringLiteral("not_linked"); }
    QString accountReason() const;
    QString qrState() const;
    Q_INVOKABLE void accountQrClicked();

signals:
    void languageChanged();
    void themeChanged();
    void performanceModeChanged();
    void currentPageChanged();
    void statusMessageChanged();
    void capabilitiesChanged();
    void outputPathsChanged();
    void scenesChanged();
    void settingsChanged();
    void rtmpChanged();
    void preflightChanged();
    void streamStateChanged();
    void chatChanged();
    void alertsChanged();
    void leaderboardChanged();
    void viewerCountChanged();
    void performanceChanged();
    void diagnosticsChanged();
    void overlayChanged();
    void accountChanged();

private:
    void loadSettings();
    void persistSettings();
    void loadScenes();
    void persistScenes();
    QString dataFilePath(const QString& fileName) const;
    void logLine(const QString& level, const QString& message);
    void setStatus(const QString& message);
    void refreshOutputPaths();
    void handleEvent(AppEvent event);
    void refreshLeaderboardSnapshot();
    QVariantList boardToVariant(const std::vector<dz::core::Leaderboard::Entry>& entries,
                                bool isTest) const;

    dz::core::AppSettings m_settings;
    dz::core::SceneCollection m_scenes;
    dz::core::OutputSelector m_outputSelector;
    dz::core::AlertQueue m_alertQueue{50, 3000};
    dz::core::Leaderboard m_leaderboard{false};     // real events only
    dz::core::Leaderboard m_testLeaderboard{true};  // labeled TEST board
    dz::core::Logger m_logger{500};
    dz::core::PerfHistory m_perfHistory{120};

    ObsEngine m_engine;
    OverlayServer m_overlay;
    SystemMonitor m_monitor;
    OfficialProvider m_officialProvider;
    CommunityProvider m_communityProvider;
    TestProvider m_testProvider;
    QTimer m_perfTimer;

    QString m_currentPage = QStringLiteral("dashboard");
    QString m_statusMessage;
    QVariantList m_capabilities;
    QVariantList m_outputPaths;
    QString m_recommendedPath;
    QString m_selectedOutputPath;
    QVariantList m_preflight;

    QString m_rtmpUrl;
    bool m_hasStreamKey = false;
    bool m_isLive = false;
    bool m_isRecording = false;
    QString m_streamStatus;
    QString m_recordingStatus;

    QVariantList m_chatMessages;
    QVariantList m_alerts;
    qint64 m_viewerCount = 0;
    quint64 m_eventSequence = 0;

    bool m_perfValid = false;
    double m_cpuPercent = 0.0;
    double m_processCpuPercent = 0.0;
    double m_memoryPercent = 0.0;
    double m_usedMemoryMb = 0.0;
    double m_totalMemoryMb = 0.0;
    std::deque<double> m_cpuHistory;

    QStringList m_diagnostics;
};
