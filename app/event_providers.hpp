#pragma once

#include "app_event.hpp"

#include <QString>

// Event providers. Honesty rules:
//  - OfficialProvider: unavailable until TikTok grants official access and
//    an Auth Broker is deployed. It never asks for a TikTok password and
//    never touches cookies/session tokens.
//  - CommunityProvider: disabled by default, explicit opt-in only, and has
//    NO hardcoded unofficial endpoint. With no endpoint configured by the
//    user it reports unavailable instead of inventing a connection.
//  - TestProvider: generates clearly labeled TEST events on demand so the
//    UI/alerts/overlay pipeline can be exercised. Test events are marked
//    isTest=true and source="test" everywhere they appear.
class OfficialProvider {
public:
    bool isAvailable() const { return false; }
    QString unavailableReason() const;
    bool start(QString& reason);
    void stop() {}
};

class CommunityProvider {
public:
    void setOptedIn(bool optedIn) { m_optedIn = optedIn; }
    bool optedIn() const { return m_optedIn; }
    // No default endpoint is shipped. Empty until the user configures one
    // they are entitled to use.
    void setEndpoint(const QString& endpoint) { m_endpoint = endpoint.trimmed(); }
    QString endpoint() const { return m_endpoint; }
    bool start(QString& reason);
    void stop() {}

private:
    bool m_optedIn = false;
    QString m_endpoint;
};

class TestProvider {
public:
    // kind: chat, follow, gift, like, join, subscribe, share.
    // Unknown kinds fall back to chat. Always labeled TEST.
    AppEvent makeEvent(const QString& kind);

private:
    int m_counter = 0;
};
