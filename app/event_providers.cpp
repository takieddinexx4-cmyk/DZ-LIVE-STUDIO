#include "event_providers.hpp"

#include <QDateTime>

QString OfficialProvider::unavailableReason() const {
    return QStringLiteral(
        "Official TikTok LIVE access is not available in this build. It requires "
        "TikTok approval and a deployed Auth Broker. DZ LIVE STUDIO never asks for "
        "your TikTok password and never uses cookies or session tokens.");
}

bool OfficialProvider::start(QString& reason) {
    reason = unavailableReason();
    return false;
}

bool CommunityProvider::start(QString& reason) {
    if (!m_optedIn) {
        reason = QStringLiteral(
            "Community provider is disabled. It is off by default and only runs "
            "after explicit opt-in in Settings.");
        return false;
    }
    if (m_endpoint.isEmpty()) {
        reason = QStringLiteral(
            "Community provider is enabled but no endpoint is configured. This "
            "build ships no unofficial endpoint, so no connection was made. "
            "Configure an endpoint you are entitled to use, or keep it disabled.");
        return false;
    }
    reason = QStringLiteral(
        "Community provider endpoint transport is not implemented in this build; "
        "no connection was made and no events will arrive from it.");
    return false;
}

AppEvent TestProvider::makeEvent(const QString& kind) {
    ++m_counter;
    AppEvent event;
    event.isTest = true;
    event.source = QStringLiteral("test");
    event.timestampMs = QDateTime::currentMSecsSinceEpoch();
    event.user = QStringLiteral("test_user_%1").arg(m_counter);
    event.displayName = QStringLiteral("TEST User %1").arg(m_counter);

    const QString k = kind.trimmed().toLower();
    if (k == QStringLiteral("follow")) {
        event.type = QStringLiteral("follow");
        event.message = QStringLiteral("TEST follow event");
    } else if (k == QStringLiteral("gift")) {
        event.type = QStringLiteral("gift");
        event.giftName = QStringLiteral("TEST Gift");
        event.giftCount = 1;
        event.coins = 1; // TEST-only unit so the labeled test board can rank; not a real value.
        event.message = QStringLiteral("TEST gift event");
    } else if (k == QStringLiteral("like")) {
        event.type = QStringLiteral("like");
        event.likeCount = 1;
        event.message = QStringLiteral("TEST like event");
    } else if (k == QStringLiteral("join")) {
        event.type = QStringLiteral("join");
        event.message = QStringLiteral("TEST join event");
    } else if (k == QStringLiteral("subscribe")) {
        event.type = QStringLiteral("subscribe");
        event.message = QStringLiteral("TEST subscribe event");
    } else if (k == QStringLiteral("share")) {
        event.type = QStringLiteral("share");
        event.message = QStringLiteral("TEST share event");
    } else {
        event.type = QStringLiteral("chat");
        event.message = QStringLiteral("TEST chat message %1").arg(m_counter);
    }
    return event;
}
